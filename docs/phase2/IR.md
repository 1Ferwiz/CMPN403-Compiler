# Quadruple contract

Every instruction is `(op, arg1, arg2, result)`. Empty operands are printed as `_`. A program contains a class layout table, a top-level instruction region, and separately named callable regions. Match the wire format in [HANDOFF](HANDOFF.md). See the [final report](../final_report.md#3-quadruples) for sample instructions.

| Operations | Fields and effect |
|---|---|
| `ASSIGN` | Value, empty, destination. Copy the value into a resolved variable or temporary. |
| `ADD SUB MUL DIV MOD` and `LT LE GT GE EQ NE` | Left value, right value, result temporary. Primitive type rules come from semantic analysis. |
| `NEG NOT I2F` | Operand, empty, result temporary. Unary plus reuses its operand. `I2F` is the widening bonus. |
| `LABEL` and `JMP` | Empty, empty, label. Label names are unique within a region. |
| `JMP_IF_FALSE` and `JMP_IF_TRUE` | Bool condition, empty, target label. The other edge falls through. |
| `PARAM` | Zero-based incoming slot, empty, resolved parameter symbol. Member callables bind slot zero to the receiver. |
| `ARG` | Evaluated operand, zero-based slot, empty. Emit a contiguous, ordered run of ARG instructions right before its call. |
| `CALL` | Resolved function, argument count, result temporary or empty for void. |
| `RET` | Return value or empty, empty, empty. A reachable void fall-through emits a void return. |
| `CLASS` | Class ID, empty, empty. Emit in the class layout table. |
| `FIELD` | Field ID, typed default or literal initializer, class ID. The field type is also available in symbol metadata. Emit in the layout table. |
| `OBJ_NEW` | Class ID, empty, object symbol. Establish independent storage with all field defaults initialized. |
| `LOAD_FIELD` | Receiver, field ID, result temporary. |
| `STORE_FIELD` | Receiver, field ID, value to write. |
| `CALL_METHOD` | Resolved method, argument count including receiver, result temporary or empty for void. Receiver is ARG slot zero. |
| `CALL_CTOR` | Resolved constructor, argument count including receiver, empty result. Run after OBJ_NEW. Default construction without a declared constructor needs only OBJ_NEW. |

Operands retain kind and identity internally. Use distinct operand kinds for missing operands, typed literals, resolved symbols and members, class IDs, temporaries, labels and argument slots. The formatter escapes string literals and distinguishes their text from identifiers. Give instructions source spans for debug and test output where useful.

## Lowering rules

- Emit left operands and arguments in source order. Evaluate nested calls and materialize argument values before emitting the outer call's ARG instructions. Preserve an earlier argument value if a later argument can mutate the same variable or field.
- When a call omits trailing default parameters, semantic analysis appends the validated closed expressions after explicit arguments. The existing argument generator evaluates the complete list, applies annotated widening, and emits every ARG slot. Method and constructor calls also include the receiver at slot zero.
- Short-circuit boolean operators use branch labels. If the result is needed as a value, assign both reachable outcomes to one bool temporary and join at a common label.
- If/else uses a conditional branch and a join. While continues to its condition. For continues to its update and then its condition. Do-while and repeat-until continue to their trailing condition. Repeat-until repeats when the condition is false.
- A switch saves its selector once, emits comparisons to signed case values and then jumps to a matching label, a default label or the end. Emit section bodies consecutively for fall-through. A break jumps to the nearest loop or switch exit. A continue uses the nearest loop's continuation label even inside a switch.
- Give each resolved callable a separate region with named parameters and its own temporary and label allocation. Top-level execution follows source order through the top-level region. A class layout entry and a function or method definition contribute metadata or a callable region.
- Lower a compound field update as receiver evaluation, field load, right-side evaluation, operator and field store. Reuse the same receiver. Ordinary compound assignments read the existing value before the right side and save it when the right side can change the target.
- Prefix and postfix updates use ADD or SUB and then ASSIGN (or LOAD_FIELD and STORE_FIELD). A postfix expression captures the old value before the write; a prefix expression yields the new temporary. Discarded update results require no snapshot. Earlier variable operands are preserved when a later expression can mutate them.
- Emit widening at the exact operand selected by semantics. Reuse the resulting temporary in subsequent operations. Object creation supplies the receiver to the constructor, and method calls supply the current or explicit receiver to their target.
- Validate region-local labels and jumps, contiguous ARG slots and arity, resolved symbol identities, and the absence of any semantic-error operand before presenting the IR as valid.

## Illustrative output

For `int x = 5 + 2 * 3;`, with resolved symbol `x#1`:

```text
(MUL, 2, 3, t1)
(ADD, 5, t1, t2)
(ASSIGN, t2, _, x#1)
```

Document every opcode that the final compiler emits, its fields, and at least one example of field access, object creation, method invocation and constructor invocation.

## Emitted format (as implemented)

The compiler prints regions in this order: `[layout]`, `[main]`, then `[function f]`, `[constructor C.C]` and `[method C.m]` regions. Constructors are named `Class.Class`. Symbols print as `name#ordinal` (`x#1`); the receiver prints as `this`. Temporaries `tN` and labels `LN` restart in every region. Operand kinds: none (`_`), int/float/bool/string/char literal, symbol, temporary, label, class, member (`Class.member`), slot and count.

Real output for a class with a constructor, method call and widening:

```text
[layout]
(CLASS, Counter, _, _)
(FIELD, Counter.value, 1, Counter)
[main]
(OBJ_NEW, Counter, _, c#1)
(ARG, c#1, 0, _)
(ARG, 5, 1, _)
(CALL_CTOR, Counter.Counter, 2, _)
(ARG, c#1, 0, _)
(ARG, 2, 1, _)
(CALL_METHOD, Counter.inc, 2, _)
(I2F, v#1, _, t2)
[method Counter.inc]
(PARAM, 0, _, this)
(PARAM, 1, _, a#1)
(LOAD_FIELD, this, Counter.value, t1)
(ADD, t1, a#1, t2)
(STORE_FIELD, this, Counter.value, t2)
(RET, _, _, _)
```

Quadruples are produced only when the program has no errors; otherwise the report says they were not generated.
