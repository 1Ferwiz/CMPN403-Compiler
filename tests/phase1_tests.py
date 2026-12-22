#!/usr/bin/env python3
"""CoreLang Phase I end-to-end acceptance tests. Run from repository root.
Uses actual compiler executable, not mock tokens. No project files are changed.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile
import re

# (name, source, expected exit code, optional diagnostic substring)
CASES = []
def valid(name, source): CASES.append((name, source, 0, None))
def invalid(name, source, diagnostic='Syntax error'): CASES.append((name, source, 1, diagnostic))
def lexical(name, source, diagnostic='Lexical error'): invalid(name, source, diagnostic)

valid('empty', '')
valid('whitespace', ' \t\r\n\n')
valid('empty statements and blocks', '; {} { ; {} }')
valid('primitive types', 'int i; float f = 1.25; bool b = true; string s = "hello";')
valid('character declarations', "char a='A', digit='7'; const char ch='#'; char character=' '; char empty;")
valid('character escapes', r"char a='\n'; char b='\t'; char c='\r'; char d='\0'; char e='\''; char f='\\';")
valid('character signatures and attributes', "class C {char ch='A'; char get(char x){return x;}}; char f(char a){return a;}")
lexical('empty character', "char c='';", 'exactly one character')
lexical('multi-character literal', "char c='AB';", 'exactly one character')
lexical('character invalid escape', r"char c='\q';", 'invalid escape sequence in character literal')
lexical('character raw control', "char c='\t';", 'printable ASCII')
lexical('character raw newline', "char c='\n", 'newline in character literal')
lexical('unterminated character', "char c='a", 'unterminated character literal')
lexical('character non-ASCII', "char c='é';", 'printable ASCII')
lexical('location after character', "char c='a'; @", 'Lexical error at line 1, column 13:')
valid('multiple declarations', 'int x=1,y,z=3; float f,g=2.0;')
valid('constants', 'const int N=10; const float P=3.14; const bool B=false; const string S="a";')
valid('arithmetic operators', 'int x=5+3*2-8/4%2; int y=(5+3)*2;')
valid('unary operators', 'int x=- - +5; bool b=! !true;')
valid('relational and equality', 'bool b=1<2 && 2<=3 && 3>2 && 3>=2 && 1==1 && 1!=2;')
valid('logical precedence', 'bool b=true || false && !false;')
valid('all assignments', 'int x=1; x=2; x+=2; x-=1; x*=2; x/=2; x%=2;')
valid('all updates', 'int x=0; x++; x--; ++x; --x;')
valid('prefix and postfix update expressions', 'int x=5; int a=x++, b=++x, c=x--, d=--x; a=x++ + ++x;')
valid('updates in conditions and returns', 'int f(int x){if(x++>1){return --x;} return x--; }')
valid('updates in arguments and loops', 'int f(int x){return x;} int x=0; int y=f(x++); for(;++x<5;x--){break;}')
valid('member update expressions', 'class C{int x; int f(){return ++this.x + x--;}}; C c; int y=c.x++ + --c.x;')
valid('if', 'if (true) {}')
valid('if else', 'if (true) {;} else {;}')
valid('else if', 'if (true) {} else if (false) {} else {}')
valid('nested if', 'if (true) { if(false) {} else {} } else {}')
valid('while', 'int x=3; while(x>0){x--; continue;}')
valid('do while', 'int x=0; do {x++;} while(x<5);')
valid('repeat until', 'int x=0; repeat {x++;} until(x==5);')
valid('for declaration', 'for(int i=0;i<10;i++){;}')
valid('for assignment', 'int i; for(i=0;i<10;i+=2){;}')
valid('for empty clauses', 'for(;;){break;}')
valid('for partial clauses', 'int i=0; for(;i<3;){i++;} for(i=0;;++i){break;}')
valid('switch signed cases and fallthrough', 'switch(1){case -1: case +2: break; case 3: {} default: ;}')
valid('switch no default', 'switch(1){case 1: break;}')
valid('empty switch', 'switch(1){}')
valid('default only', 'switch(1){default: ;}')
valid('nested scopes and interleaved declarations', 'int x=1; {int x=2; x++; int y=3; {int z=y;}}')
valid('functions and parameters', 'int sum(int a,int b){return a+b;} void reset(){return;} int x=sum(1,2); reset();')
valid('default parameters', 'int add(int a,int b=10,int c=20){return a+b+c;} int x=add(1);')
valid('default expressions and types', 'float f(float x=2+3){return x;} bool b(bool x=!false){return x;} char c(char x=\'A\'){return x;} string s(string x="hi"){return x;}')
valid('method and constructor defaults', 'class C{C(int x=1){} int f(int x=2){return x;}}; C c; int x=c.f();')
valid('invalid default parameter order deferred', 'int f(int a=1,int b){return b;}')
invalid('missing default expression', 'int f(int a=){return a;}')
valid('all parameter and return types', 'float f(float x){return x;} bool b(bool x){return x;} string s(string x){return x;}')
valid('recursive functions', 'int f(int n){if(n==0){return 1;} return n*f(n-1);}')
valid('nested calls', 'int f(int x){return x;} int y=f(f(1)+f(2));')
valid('empty class', 'class Empty {}; Empty e;')
valid('attributes and defaults', 'class C {int i; float f=-2.5; bool b=true; string s="x"; int n=+2;}; C c;')
valid('methods and this', 'class C {int x; void set(int x){this.x=x;} int get(){return this.x;} }; C c; c.set(4); int y=c.get();')
valid('implicit member reference and this call', 'class C {int x; int get(){return x;} int again(){return this.get();}};')
valid('constructors', 'class C {int x; C(int a){this.x=a;}}; C c(3);')
valid('zero argument object forms', 'class C {}; C a; C b();')
valid('multiple constructor arguments', 'class C { C(string s,int n){} }; C c("a",2);')
valid('member read write update', 'class C {int x;}; C c; c.x=3; c.x+=2; c.x++; --c.x; int y=c.x;')
valid('local class', '{class C {}; C c;}')
valid('keyword prefixes and case sensitivity', 'int integer=1, whileLoop=2, _x=3, Int=4, x9=5;')
valid('numeric literals', 'int x=00012; float y=0.5; float z=12.0; int n=-5;')
valid('strings and escapes', r'string a=""; string b="hello\n\t\"\\world"; string c="// /* */";')
valid('single line comment at EOF', 'int x; // last comment')
valid('block comment and stars', '/* start ** */ int /* inline */ x; /* end\nline */')
valid('division versus comments', 'int x=8/2; x/=2; // x\n/* block */ x=x/2;')
valid('CRLF source', 'int x;\r\nint y;\r\n')
valid('CR source', 'int x;\rint y;\r')
valid('semantic errors deferred', 'UnknownClass c; int x; int y=x; int z="bad"; break; continue; return; this.x=1; c.m();')
valid('semantic duplicate declarations deferred', 'int x; int x; class C {}; class C {};')
valid('semantic constant modification deferred', 'const int N=1; N=2;')
valid('semantic constructor name deferred', 'class C {D(){}};')
valid('semantic duplicate case deferred', 'switch(1){case 1: case 1: break;}')
valid('long declaration list', 'int '+','.join('v'+str(i) for i in range(1000))+';')
valid('many statements', 'int x;\n'*1500)
valid('nested blocks stress', '{'*100+';'+'}'*100)

invalid('missing semicolon','int x')
invalid('missing identifier','int ;')
invalid('missing initializer','int x=;')
invalid('trailing declaration comma','int x,;')
invalid('constant no initializer','const int N;')
invalid('multiple constants','const int A=1,B=2;')
invalid('void variable','void x;')
invalid('void parameter','void f(void x){}')
invalid('object parameter','void f(C c){}')
invalid('object return','C f(){}')
invalid('prototype','int f();')
invalid('nested ordinary function','{int f(){return 1;}}')
invalid('missing function parameter name','int f(int){}')
invalid('trailing argument comma','f(1,);')
invalid('missing operand','int x=5+;')
invalid('unbalanced parentheses','int x=(5+2;')
invalid('expression statement','x+2;')
invalid('chained assignment','a=b=c;')
valid('update in expression','int x=y++;')
invalid('update literal','int x=++1;')
invalid('update call result','int x=f()++;')
invalid('update twice','int x=y++++;')
invalid('update arbitrary expression','int x=(y+1)++;')
valid('single statement conditional','if(true) x=1;')
valid('single statement else','if(true) x++; else x--;')
valid('dangling else binds to inner if','if(true) if(false) x++; else x--;')
valid('conditional break and continue','while(true){if(++x>=7)break; if(x==4)continue;}')
valid('unbraced return','int f(bool b){if(b)return 1;else return 0;}')
invalid('unbraced declaration in if','if(true) int x;')
invalid('unbraced while still invalid','while(true) break;')
invalid('orphan else','else {}')
invalid('while missing parenthesis','while(true {}')
invalid('do while missing semicolon','do {} while(true)')
invalid('repeat missing semicolon','repeat {} until(true)')
invalid('for missing separator','for(i=0;i<3 i++){}')
invalid('for constant initializer','for(const int i=0;;){}')
invalid('for call update','for(;;f()){}')
invalid('switch float case','switch(1){case 1.5: break;}')
invalid('switch expression case','switch(1){case 1+2: break;}')
invalid('duplicate default','switch(1){default: default:;}')
invalid('default before case','switch(1){default: case 1:;}')
invalid('case outside switch','case 1:;')
invalid('class missing semicolon','class C {}')
invalid('class multiple attributes','class C {int a,b;};')
invalid('attribute expression','class C {int a=1+2;};')
invalid('object attribute','class C {D d;};')
invalid('direct nested class','class C {class D {};};')
invalid('constructor outside class','C(){}')
invalid('object copy initializer','C c=d;')
invalid('new syntax unsupported','C c=new C();')
invalid('member chain','a.b.c=1;')
invalid('bare this','this=1;')
invalid('unclosed block','{int x;')
invalid('keyword as identifier','int while;')
invalid('leading decimal point','float x=.5;')
invalid('trailing decimal point','float x=5.;')
invalid('scientific notation','float x=1e3;')
invalid('consecutive increment tokens in expression','int x=--5;')
lexical('unknown character','int x=@;')
lexical('invalid trailing character','int x; @')
lexical('unsupported array brackets','int x[3];')
lexical('unsupported single ampersand','bool b=true & false;')
lexical('unsupported single pipe','bool b=true | false;')
lexical('invalid escape',r'string s="bad\q";', 'invalid escape sequence')
lexical('unterminated string','string s="bad', 'unterminated string literal')
lexical('trailing string backslash','string s="bad\\', 'unterminated string literal')
lexical('raw newline in string','string s="bad\nmore";', 'newline in string literal')
lexical('unterminated block comment','int x; /* bad', 'unterminated block comment')
lexical('comment only unterminated','/*', 'unterminated block comment')
invalid('EOF position no newline','int x','Syntax error at line 1, column 6:')
invalid('EOF position LF','int x\n','Syntax error at line 2, column 1:')
invalid('EOF position CRLF','int x\r\n','Syntax error at line 2, column 1:')
invalid('EOF position CR','int x\r','Syntax error at line 2, column 1:')
lexical('location after multiline comment','/* a\n b */\nint @;', 'Lexical error at line 3, column 5:')
lexical('location after CRLF comment','/* a\r\n b */\r\nint @;', 'Lexical error at line 3, column 5:')
lexical('location after single line comment','// hi\nint @;', 'Lexical error at line 2, column 5:')
lexical('location after string','string s="abc"; @', 'Lexical error at line 1, column 17:')
lexical('location after tab','\t@','Lexical error at line 1, column 2:')
lexical('unterminated comment opening location','\n  /* abc','Lexical error at line 2, column 3:')

# (name, source, diagnostics that must all appear). The parser recovers from
# each error and keeps reporting later, independent ones.
RECOVERY = [
    ('two statement errors', 'int a = ;\nint b = 2;\nint c = 3 +;\n',
     ['line 1, column 9', 'line 3, column 12']),
    ('later valid code still parses', 'int a = ;\nint b = 2;\nint c = b + ;\nint d = 4;\n',
     ['line 1, column 9', 'line 3, column 13']),
    ('bad condition keeps block', 'if (1 > ) { int x = 1; }\nint y = ;\n',
     ['line 1, column 9', 'line 2, column 9']),
    ('bad while condition', 'while ( ) { }\nint y = ;\n',
     ['line 1, column 9', 'line 2, column 9']),
    ('lexical error with syntax errors', 'int a = @;\nint b = ;\n',
     ['Lexical error at line 1, column 9', 'Syntax error at line 2, column 9']),
    ('error inside nested block', '{ { int a = ; } int b = ; }\nint c = ;\n',
     ['line 1, column 13', 'line 1, column 25', 'line 2, column 9']),
    ('class member error', 'class C { int a = 1 + 2; int b; };\nint z = ;\n',
     ['Syntax error at line 1', 'line 2, column 9']),
    ('bad parameter list', 'int f(int) { return 1; }\nint z = ;\n',
     ['Syntax error at line 1', 'line 2, column 9']),
    ('EOF inside block', '{ int a;\n', ['Syntax error at line 2, column 1']),
]


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--compiler', default='build/compiler')
    ap.add_argument('--demo', default='examples/demo.core')
    args=ap.parse_args()
    compiler=Path(args.compiler).resolve()
    if not compiler.is_file(): ap.error(f'compiler not found: {compiler}; run make first')
    passed=total=0
    def check(name, argv, expected, diagnostic=None):
        nonlocal passed,total
        total+=1
        try:
            p=subprocess.run([str(compiler),*map(str,argv)],capture_output=True,text=True,errors='replace',timeout=10)
            ok=p.returncode==expected and (diagnostic is None or diagnostic in p.stderr)
            if expected==0:
                ok=ok and 'Parsing successful.' in p.stdout and not p.stderr.strip()
            print(('PASS ' if ok else 'FAIL ')+name)
            if not ok: print(f'  expected exit={expected}, diagnostic={diagnostic!r}; got exit={p.returncode}\n  stdout={p.stdout!r}\n  stderr={p.stderr!r}')
            passed+=int(ok)
        except subprocess.TimeoutExpired: print('FAIL '+name+' (timeout)')
    with tempfile.TemporaryDirectory(prefix='corelang-phase1-') as tmp:
        for i,(name,source,code,diagnostic) in enumerate(CASES):
            path=Path(tmp)/f'{i:03}.core'
            path.write_bytes(source.encode('utf-8'))
            check(name,['--syntax-only',path],code,diagnostic)
        for j,(name,source,needles) in enumerate(RECOVERY):
            total+=1
            path=Path(tmp)/f'recovery{j:03}.core'
            path.write_bytes(source.encode('utf-8'))
            p=subprocess.run([str(compiler),'--syntax-only',str(path)],capture_output=True,text=True,errors='replace',timeout=10)
            ok=p.returncode==1 and all(n in p.stderr for n in needles)
            print(('PASS ' if ok else 'FAIL ')+'recovery: '+name)
            if not ok: print(f'  expected exit=1 and {needles!r}; got exit={p.returncode}\n  stderr={p.stderr!r}')
            passed+=int(ok)
        check('CLI missing argument',[],1,'Usage:')
        check('CLI extra argument',['a','b'],1,'Usage:')
        check('CLI missing file',[Path(tmp)/'absent.core'],1,'Cannot open source file')
    check('repository demo',['--syntax-only',Path(args.demo).resolve()],0)
    print(f'\n{passed}/{total} Phase I end-to-end tests passed.')
    return 0 if passed==total else 1

if __name__=='__main__': raise SystemExit(main())
