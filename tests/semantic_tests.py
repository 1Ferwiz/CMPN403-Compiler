#!/usr/bin/env python3
"""Data-driven tests for semantic and flow analysis.

Each case is (name, source, expected). `expected` lists diagnostics as
(severity, line, text-fragment). The case passes when the compiler reports
exactly the listed errors (no more, no fewer) and every listed warning.
Cases with no expected errors must compile successfully (exit status 0).
"""

import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

E, W = "error", "warning"

CASES = [
    # ---- declarations and scopes ------------------------------------------
    ("clean program", "int x = 1;\nint y = x + 2;\ny = y * 2;\n", []),
    ("duplicate variable", "int x = 1;\nfloat x = 2.0;\n", [(E, 2, "duplicate declaration of 'x'")]),
    ("shadowing is legal", "int x = 1;\n{ float x = 2.5; x = x + 1.0; }\nx = x + 1;\n", []),
    ("initializer sees outer name", "int x = 1;\n{ int x = x + 1; x = x + 1; }\nx = x + 1;\n", []),
    ("undeclared variable", "int y = z + 1;\ny = y + 1;\n", [(E, 1, "undeclared variable 'z'")]),
    ("use before declaration", "x = 1;\nint x = 0;\n", [(E, 1, "undeclared variable 'x'")]),
    ("block variable not visible outside", "{ int a = 1; a = a + 1; }\na = 2;\n", [(E, 2, "undeclared variable 'a'")]),
    ("constant write", "const int K = 1;\nK = 2;\n", [(E, 2, "cannot modify constant 'K'")]),
    ("constant increment", "const int K = 1;\nK++;\n", [(E, 2, "cannot modify constant 'K'")]),
    ("for scope", "for (int i = 0; i < 2; i++) { }\ni = 1;\n", [(E, 2, "undeclared variable 'i'")]),
    ("same name twice in switch scope", "int s = 1;\nswitch (s) { case 1: int a = 1; a++; break; case 2: int a = 2; a++; }\n", [(E, 2, "duplicate declaration of 'a'")]),
    # ---- types --------------------------------------------------------------
    ("character equality and order", "char a='A'; char b='z'; bool c=a<b; c=a!=b;", []),
    ("character parameter return and field", "class C{char ch; char set(char x){this.ch=x; return this.ch;}}; C c; char a=c.set('A');", []),
    ("character type mismatch", "char a=1;\nint b='A';\nstring c='x';", [(E, 1, "expected char, got int"), (E, 2, "expected int, got char"), (E, 3, "expected string, got char")]),
    ("character arithmetic", "char a='A';\nint b=a+1;", [(E, 2, "requires numeric operands")]),
    ("character mixed comparison", "bool a='A'==65;", [(E, 1, "cannot compare")]),
    ("character uninitialized", "char a;\nchar b=a;", [(E, 2, "used before")]),
    ("character constant write", "const char a='A';\na='B';", [(E, 2, "cannot modify constant")]),
    ("character update rejected", "char a='A';\na++;", [(E, 2, "requires a numeric variable")]),
    ("all update values", "int x=5; int a=x++; int b=++x; int c=x--; int d=--x;", []),
    ("float update values", "float f=1.5; float a=f++; float b=--f;", []),
    ("expression update constant", "const int n=5;\nint a=++n;", [(E, 2, "cannot modify constant")]),
    ("expression update string", "string s=\"x\";\nstring a=s--;", [(E, 2, "requires a numeric variable")]),
    ("expression update bool", "bool b=true;\nbool v=++b;", [(E, 2, "requires a numeric variable")]),
    ("expression update char", "char c='A';\nchar d=c++;", [(E, 2, "requires a numeric variable")]),
    ("expression update before initialization", "int x;\nint a=x++;", [(E, 2, "used before")]),
    ("expression update unknown variable", "int a=++x;", [(E, 1, "undeclared variable")]),
    ("expression update object fields", "class C{int x; int bump(){return ++this.x;}}; C c; int a=c.x--; int b=c.bump();", []),
    ("short circuit skips update", "int x; bool b=false && (++x>0); bool c=true || (x-->0);", []),
    ("short circuit requires update", "int x;\nbool b=true && (++x>0);", [(E, 2, "used before")]),
    ("compound reads target before RHS call", "int x; int init(){ x=1; return 2; }\nx+=init();", [(E, 2, "used before")]),
    ("string to int", "int x = \"a\";\nx = x + 1;\n", [(E, 1, "expected int, got string")]),
    ("int to float widening", "float f = 1;\nf = f + 2;\nint i = 3;\nf = i;\nf = f * 2.0;\n", []),
    ("float to int narrowing", "int i = 1.5;\ni = i + 1;\n", [(E, 1, "expected int, got float")]),
    ("bool from int", "bool b = 1;\nb = !b;\n", [(E, 1, "expected bool, got int")]),
    ("arithmetic on bool", "bool b = true;\nint x = b + 1;\nx++;\n", [(E, 2, "requires numeric operands")]),
    ("modulo on float", "float f = 1.5;\nfloat g = f % 2.0;\ng++;\n", [(E, 2, "requires int operands")]),
    ("string concatenation", "string a = \"x\";\nstring b = a + a;\nb = b;\n", [(E, 2, "string concatenation")]),
    ("not on int", "int x = 1;\nbool b = !x;\nb = !b;\n", [(E, 2, "requires a bool operand")]),
    ("logical on int", "int x = 1;\nbool b = x && true;\nb = !b;\n", [(E, 2, "requires bool operands")]),
    ("comparison mixed numeric", "int i = 1;\nfloat f = 2.0;\nbool b = i < f;\nb = i == f;\nb = !b;\n", []),
    ("compare string to int", "string s = \"a\";\nbool b = s == 1;\nb = !b;\n", [(E, 2, "cannot compare")]),
    ("order strings", "string s = \"a\";\nbool b = s < s;\nb = !b;\n", [(E, 2, "requires numeric operands")]),
    ("compound narrowing", "int i = 1;\ni += 1.5;\n", [(E, 2, "expected int, got float")]),
    ("compound on string", "string s = \"a\";\ns += \"b\";\n", [(E, 2, "requires numeric operands")]),
    ("increment bool", "bool b = true;\nb++;\n", [(E, 2, "requires a numeric variable")]),
    ("condition not bool", "int x = 1;\nif (x) { x = 2; }\nwhile (x) { x--; }\n", [(E, 2, "condition of 'if'"), (E, 3, "condition of 'while'")]),
    ("switch needs int", "float f = 1.0;\nswitch (f) { default: f = 2.0; }\n", [(E, 2, "switch expression must be int")]),
    ("duplicate case", "int x = 1;\nswitch (x) { case 1: break; case 1: break; case -1: break; case +1: break; }\n", [(E, 2, "duplicate case value 1"), (E, 2, "duplicate case value 1")]),
    ("int literal out of range", "int x = 2147483648;\nx++;\n", [(E, 1, "out of range")]),
    ("min int literal", "int x = -2147483648;\nx++;\n", []),
    # ---- control statements ------------------------------------------------
    ("unbraced if assignment", "int x; bool b=true; if(b) x=1; else x=2; int y=x;", []),
    ("dangling else associates nearest if", "int x; if(false) if(false) x=1; else x=2;\nint y=x;", [(E, 2, "used before")]),
    ("braces attach else to outer if", "int x; if(false){if(false)x=1;}else x=2; int y=x;", []),
    ("unbraced if returns", "int f(bool b){if(b)return 1;else return 0;} int x=f(true);", []),
    ("conditional loop break and continue", "int x=0; while(x<10){if(++x>=7)break; if(x==4)continue;} int y=x;", []),
    ("unbraced break outside loop", "if(true) break;", [(E, 1, "'break' outside")]),
    ("break outside", "break;\n", [(E, 1, "'break' outside")]),
    ("continue in switch only", "int x = 1;\nswitch (x) { case 1: continue; }\n", [(E, 2, "'continue' outside")]),
    ("break in loop and switch", "int x = 1;\nwhile (x < 3) { x++; if (x == 2) { break; } continue; }\nswitch (x) { case 3: break; }\n", []),
    ("return at top level", "return;\n", [(E, 1, "'return' outside")]),
    # ---- functions ---------------------------------------------------------
    ("defaults all argument counts", "int add(int a,int b=10,int c=20){return a+b+c;} int x=add(1,2,3); int y=add(1,2); int z=add(1);", []),
    ("defaults all primitive types", "float f(float x=2){return x;} bool b(bool x=true){return !x;} char c(char x='A'){return x;} string s(string x=\"hi\"){return x;} float y=f(); bool z=b(); char v=c(); string w=s();", []),
    ("default expression precedence", "int f(int x=2+3*4){return x;} int y=f();", []),
    ("default missing required argument", "int f(int a,int b=10){return a+b;}\nint x=f();", [(E, 2, "expected 1 to 2, got 0")]),
    ("default too many arguments", "int f(int a=1){return a;}\nint x=f(1,2);", [(E, 2, "expected 0 to 1, got 2")]),
    ("default invalid explicit argument type", "int f(int a,int b=10){return a+b;}\nint x=f(1,\"x\");", [(E, 2, "argument 2")]),
    ("default invalid type", "int f(int a=1.5){return a;}\nint x=f();", [(E, 1, "default value of parameter 'a': expected int, got float")]),
    ("default invalid order", "int f(int a=1,int b){return a+b;}", [(E, 1, "required parameter 'b' follows a default parameter")]),
    ("default reference rejected", "const int n=1;\nint f(int a=n){return a;}", [(E, 2, "must contain only literals and pure operators")]),
    ("default call rejected", "int g(){return 1;}\nint f(int a=g()){return a;}", [(E, 2, "must contain only literals and pure operators")]),
    ("default update rejected", "int n=1;\nint f(int a=++n){return a;}", [(E, 2, "must contain only literals and pure operators")]),
    ("default recursive call", "int f(int n,int value=2){if(n<=0)return value; return f(n-1);} int x=f(3);", []),
    ("default constructor and method", "class C{int n; C(int x=2){this.n=x;} int add(int d=3){return this.n+d;}}; C c; C d(); int a=c.add(); int b=d.add(1);", []),
    ("implicit method default", "class C{int f(int n=4){return n;} int g(){return f();}}; C c; int y=c.g();", []),
    ("default constructor missing required", "class C{C(int n,int x=2){}};\nC c;", [(E, 2, "expected 1 to 2, got 0")]),
    ("uninitialized explicit defaultable argument", "float x=5.5; int y; void func(float a,float p=9.5){return;}\nfunc(9,y);", [(E, 2, "variable 'y' is used before it is initialized")]),
    ("omitted float default argument", "void func(float a,float p=9.5){return;} func(9);", []),
    ("function call ok", "int add(int a, int b) { return a + b; }\nint r = add(1, 2);\nr = r + 1;\n", []),
    ("recursion", "int fact(int n) { if (n <= 1) { return 1; } return n * fact(n - 1); }\nint r = fact(5);\nr++;\n", []),
    ("wrong arg count", "int f(int a) { return a; }\nint r = f(1, 2);\nr++;\n", [(E, 2, "wrong number of arguments")]),
    ("wrong arg type", "int f(int a) { return a; }\nint r = f(\"s\");\nr++;\n", [(E, 2, "argument 1")]),
    ("arg widening", "float f(float a) { return a; }\nfloat r = f(1);\nr = r + 1.0;\n", []),
    ("undeclared function", "int r = g(1);\nr++;\n", [(E, 1, "undeclared function 'g'")]),
    ("call before definition", "int r = g(1);\nint g(int a) { return a; }\nr++;\n", [(E, 1, "undeclared function 'g'")]),
    ("variable called", "int x = 1;\nint y = x(1);\ny++;\n", [(E, 2, "'x' is not a function")]),
    ("function as variable", "int f() { return 1; }\nint y = f;\ny++;\n", [(E, 2, "is a function, not a variable")]),
    ("void value used", "void p() { }\nint x = p();\nx++;\n", [(E, 2, "returns no value")]),
    ("void call statement", "void p() { }\np();\n", []),
    ("return value in void", "void p() { return 1; }\np();\n", [(E, 1, "cannot return a value")]),
    ("missing return value", "int f() { return; }\nint r = f();\nr++;\n", [(E, 1, "must return")]),
    ("return type mismatch", "int f() { return \"s\"; }\nint r = f();\nr++;\n", [(E, 1, "return value of 'f'")]),
    ("return widening", "float f() { return 1; }\nfloat r = f();\nr = r + 1.0;\n", []),
    ("missing return path", "int f(int a) { if (a > 0) { return 1; } }\nint r = f(1);\nr++;\n", [(E, 1, "without returning")]),
    ("all paths return", "int f(int a) { if (a > 0) { return 1; } else { return 2; } }\nint r = f(1);\nr++;\n", []),
    ("infinite loop needs no return", "int f() { while (true) { } }\nint r = f();\nr++;\n", []),
    ("duplicate function", "int f() { return 1; }\nint f() { return 2; }\nint r = f();\nr++;\n", [(E, 2, "duplicate declaration of 'f'")]),
    ("duplicate parameter", "int f(int a, int a) { return a; }\nint r = f(1, 2);\nr++;\n", [(E, 1, "duplicate declaration of 'a'")]),
    ("global captured by function", "int g = 1;\nint f() { return g; }\nint r = f();\nr++;\n", []),
    ("local not usable in method", "{ int a = 1; class C { int m() { return a; } }; C c; int r = c.m(); r++; }\n", [(E, 1, "enclosing block")]),
    # ---- classes and objects -------------------------------------------------
    ("class basics", "class P { int x; int y = 2; int sum() { return this.x + this.y; } void setX(int v) { this.x = v; } };\nP p;\np.setX(3);\nint s = p.sum();\ns++;\n", []),
    ("duplicate class", "class A { };\nclass A { };\n", [(E, 2, "duplicate class declaration 'A'")]),
    ("class vs variable name", "int A = 1;\nclass A { };\nA = 2;\n", [(E, 2, "duplicate declaration of 'A'")]),
    ("class in nested scope", "class A { };\n{ class A { }; A a; }\nA b;\n", []),
    ("unknown class", "Foo f;\n", [(E, 1, "unknown class 'Foo'")]),
    ("not a class", "int x = 1;\nx y;\ny = 2;\n", [(E, 2, "'x' is not a class")]),
    ("undeclared object", "o.f = 1;\n", [(E, 1, "undeclared object 'o'")]),
    ("not an object", "int n = 1;\nn.f = 2;\n", [(E, 2, "'n' is not an object")]),
    ("unknown attribute", "class A { int a; };\nA o;\no.b = 1;\n", [(E, 3, "no attribute 'b'")]),
    ("unknown method", "class A { };\nA o;\no.m();\n", [(E, 3, "no method 'm'")]),
    ("method used as attribute", "class A { int m() { return 1; } };\nA o;\nint x = o.m;\nx++;\n", [(E, 3, "is a method")]),
    ("attribute called", "class A { int a; };\nA o;\no.a();\n", [(E, 3, "is an attribute, not a method")]),
    ("attribute type mismatch", "class A { int a; string s; };\nA o;\no.a = \"x\";\no.s = 1;\n", [(E, 3, "expected int, got string"), (E, 4, "expected string, got int")]),
    ("attribute widening", "class A { float f; };\nA o;\no.f = 2;\no.f += 1;\n", []),
    ("attribute initializer mismatch", "class A { int a = \"s\"; };\n", [(E, 1, "initializer of attribute 'a'")]),
    ("attribute float init from int", "class A { float f = 2; };\nA o;\nfloat g = o.f;\ng++;\n", []),
    ("duplicate member", "class A { int a; void a() { } };\n", [(E, 1, "duplicate member 'a'")]),
    ("duplicate attribute", "class A { int a; int a; };\n", [(E, 1, "duplicate member 'a'")]),
    ("method arg count", "class A { void m(int v) { } };\nA o;\no.m();\n", [(E, 3, "wrong number of arguments")]),
    ("method arg type", "class A { void m(int v) { } };\nA o;\no.m(\"x\");\n", [(E, 3, "argument 1")]),
    ("this outside class", "int x = 1;\nint f() { return this.x; }\n", [(E, 2, "'this' can only be used")]),
    ("this unknown member", "class A { void m() { this.q = 1; } };\n", [(E, 1, "no attribute 'q'")]),
    ("implicit member access", "class A { int v; void inc() { v = v + 1; } int get() { return v; } void both() { inc(); } };\nA o;\no.inc();\nint r = o.get();\nr++;\n", []),
    ("member shadowed by local", "class A { int v; int get(int v) { return v; } };\nA o;\nint r = o.get(1);\nr++;\n", []),
    ("method calls sibling", "class A { void a() { this.b(); } void b() { } };\nA o;\no.a();\n", []),
    ("object assignment", "class A { };\nA x;\nA y;\nx = y;\n", [(E, 4, "cannot assign to object 'x'")]),
    ("object as value", "class A { };\nA x;\nint n = x;\nn++;\n", [(E, 3, "expected int, got A")]),
    ("constructor ok", "class A { int v; A(int s) { this.v = s; } };\nA a(3);\nint r = a.v;\nr++;\n", []),
    ("constructor arg count", "class A { A(int s) { } };\nA a(1, 2);\n", [(E, 2, "wrong number of arguments")]),
    ("constructor needs args", "class A { A(int s) { } };\nA a;\n", [(E, 2, "wrong number of arguments")]),
    ("no constructor with args", "class A { };\nA a(1);\n", [(E, 2, "has no constructor")]),
    ("constructor name mismatch", "class A { B() { } };\n", [(E, 1, "must match class name")]),
    ("second constructor", "class A { A() { } A(int s) { } };\n", [(E, 1, "already declares a constructor")]),
    ("constructor returns value", "class A { A() { return 1; } };\n", [(E, 1, "constructor cannot return a value")]),
    ("constructor widening", "class A { float f; A(float v) { this.f = v; } };\nA a(2);\nfloat r = a.f;\nr++;\n", []),
    ("object in function", "class A { int v; };\nint f() { A a; a.v = 1; return a.v; }\nint r = f();\nr++;\n", []),
    # ---- initialization ----------------------------------------------------
    ("read uninitialized", "int a;\nint b = a;\nb++;\n", [(E, 2, "'a' is used before it is initialized")]),
    ("initialized by assignment", "int a;\na = 1;\nint b = a;\nb++;\n", []),
    ("branch both assign", "int a;\nbool c = true;\nif (c) { a = 1; } else { a = 2; }\nint b = a;\nb++;\n", []),
    ("branch one assigns", "int a;\nbool c = true;\nif (c) { a = 1; }\nint b = a;\nb++;\n", [(E, 4, "'a' is used before")]),
    ("while may not run", "int a;\nint i = 0;\nwhile (i < 2) { a = 1; i++; }\nint b = a;\nb++;\n", [(E, 4, "'a' is used before")]),
    ("do-while runs once", "int a;\ndo { a = 1; } while (false);\nint b = a;\nb++;\n", []),
    ("repeat runs once", "int a;\nint i = 0;\nrepeat { a = 1; i++; } until (i > 2);\nint b = a;\nb++;\n", []),
    ("for body may not run", "int a;\nfor (int i = 0; i < 2; i++) { a = i; }\nint b = a;\nb++;\n", [(E, 3, "'a' is used before")]),
    ("switch with default", "int s = 1;\nint a;\nswitch (s) { case 1: a = 1; break; default: a = 2; }\nint b = a;\nb++;\n", []),
    ("switch without default", "int s = 1;\nint a;\nswitch (s) { case 1: a = 1; break; case 2: a = 2; break; }\nint b = a;\nb++;\n", [(E, 4, "'a' is used before")]),
    ("switch fall through", "int s = 1;\nint a;\nswitch (s) { case 1: case 2: a = 1; break; default: a = 2; }\nint b = a;\nb++;\n", []),
    ("while true break", "int a;\nwhile (true) { a = 1; break; }\nint b = a;\nb++;\n", []),
    ("compound reads first", "int a;\na += 1;\n", [(E, 2, "'a' is used before")]),
    ("increment reads first", "int a;\na++;\n", [(E, 2, "'a' is used before")]),
    ("global read by function", "int g;\nint f() { return g; }\nint r = f();\nr++;\n", [(E, 3, "'g' is used before it is initialized")]),
    ("global set before call", "int g;\nint f() { return g; }\ng = 1;\nint r = f();\nr++;\n", []),
    ("global set by function", "int g;\nvoid init() { g = 5; }\nint f() { return g; }\ninit();\nint r = f();\nr++;\n", []),
    ("global set conditionally", "int g;\nvoid init(bool c) { if (c) { g = 5; } }\nint f() { return g; }\ninit(true);\nint r = f();\nr++;\n", [(E, 5, "'g' is used before it is initialized")]),
    ("recursive summary", "int g;\nvoid init(int n) { if (n > 0) { init(n - 1); } else { g = 1; } }\nint f() { return g; }\ninit(2);\nint r = f();\nr++;\n", []),
    ("unreachable read is quiet", "int a;\nif (false) { int b = a; b++; }\n", []),
    ("short circuit init", "int a;\nbool c = true;\nbool d = c && c;\nd = !d;\n", [(W, 1, "'a'")]),
    # ---- warnings ------------------------------------------------------------
    ("unused variable", "int a = 1;\n", [(W, 1, "variable 'a' is declared but never used")]),
    ("write only is unused", "int a;\na = 1;\n", [(W, 1, "variable 'a'")]),
    ("compound counts as use", "int a = 1;\na += 1;\n", []),
    ("unused parameter", "int f(int a, int b) { return a; }\nint r = f(1, 2);\nr++;\n", [(W, 1, "parameter 'b' is never used")]),
    ("unused object", "class A { };\nA a;\n", [(W, 2, "variable 'a'")]),
    ("object use via member", "class A { int v; };\nA a;\na.v = 1;\n", []),
    # ---- semantic checks on recovered declarations --------------------------------
    ("duplicate after syntax recovery", "int a = ;\nint a = 1;\nint a = 2;\n", [(E, 1, "syntax error"), (E, 3, "duplicate declaration")]),
    ("skipped RHS reads", "bool x; bool a = false && x; bool b = true || x;", [(W, 1, "'x'")]),
    ("required RHS reads", "bool x; bool a = true && x;\nbool b = false || x;", [(E, 1, "initialized"), (E, 2, "initialized")]),
    ("required RHS writes", "int x; bool setX(){ x=1; return true; } bool a=true && setX(); int y=x;", []),
    ("skipped RHS writes", "int x; bool setX(){ x=1; return true; } bool a=true || setX(); int y=x;", [(E, 1, "initialized")]),
]

LINE = re.compile(r"^(Lexical|Syntax|Semantic) (error|warning) at line (\d+), column (\d+): (.*)$")


def main():
    compiler = Path(sys.argv[1] if len(sys.argv) > 1 else "build/compiler").resolve()
    passed = 0
    with TemporaryDirectory(prefix="corelang-semantic-") as directory:
        path = Path(directory) / "case.core"
        for name, source, expected in CASES:
            path.write_text(source, encoding="utf-8")
            result = subprocess.run([str(compiler), str(path)], capture_output=True, text=True, timeout=10)
            found = []
            for line in result.stderr.splitlines():
                match = LINE.match(line)
                if match:
                    found.append((match.group(2), int(match.group(3)), match.group(5)))

            errors = [f for f in found if f[0] == E]
            warnings = [f for f in found if f[0] == W]
            wanted_errors = [x for x in expected if x[0] == E]
            wanted_warnings = [x for x in expected if x[0] == W]

            ok = len(errors) == len(wanted_errors)
            for sev, line, text in wanted_errors:
                ok = ok and any(f[1] == line and text in f[2] for f in errors)
            for sev, line, text in wanted_warnings:
                ok = ok and any(f[1] == line and text in f[2] for f in warnings)
            ok = ok and result.returncode == (1 if wanted_errors else 0)

            print(f"{'PASS' if ok else 'FAIL'} {name}")
            if ok:
                passed += 1
            else:
                print(f"  expected: {expected}")
                print(f"  exit={result.returncode} stderr={result.stderr!r}")

    print(f"\n{passed}/{len(CASES)} semantic tests passed.")
    return 0 if passed == len(CASES) else 1


if __name__ == "__main__":
    raise SystemExit(main())
