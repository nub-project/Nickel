---
title: Grammar
description: The complete grammar and language notes.
sidebar:
  order: 1
---

Notation: `""` terminal, `[]` optional, `{}` zero or more, `|` alternative.

## Productions

```text
program       : { item } EOF

item          : import | export | function_decl | class_decl | struct_decl | interface_decl | enum_decl | extern_decl | test_block | statement
import        : "import" "{" import_name { "," import_name } "}" "from" STRING ";"
import_name   : IDENT [ "as" IDENT ]
export        : "export" ( function_decl | class_decl | struct_decl | interface_decl | enum_decl | const_decl | extern_decl )
extern_decl   : "extern" "func" IDENT "(" [ params ] ")" [ "->" result ] ";"
test_block    : "test" STRING block

function_decl : "func" IDENT [ type_params ] "(" [ params ] ")" [ "->" result ] block
type_params   : "<" type_param { "," type_param } ">"
type_param    : IDENT [ "extends" type_name ]
params        : param { "," param }
param         : type IDENT
result        : type | "void"

class_decl    : [ "abstract" | "final" ] "class" IDENT [ type_params ] [ "extends" type_name ] [ "implements" type_names ] class_body
struct_decl   : "struct" IDENT [ type_params ] [ "implements" type_names ] class_body
type_names    : type_name { "," type_name }
class_body    : "{" { [ access ] ( field | static_field | method | constructor ) } "}"
access        : "public" | "protected" | "private"
field         : [ "final" ] type IDENT ";"
static_field  : ( "static" [ "final" ] | "final" "static" ) type IDENT [ "=" expression ] ";"
method        : { "override" | "final" | "abstract" | "static" } "func" IDENT "(" [ params ] ")" [ "->" result ] ( block | ";" )
constructor   : "constructor" "(" [ params ] ")" block
interface_decl: "interface" IDENT [ type_params ] [ "extends" type_names ] "{" { interface_method } "}"
interface_method : "func" IDENT "(" [ params ] ")" [ "->" result ] ";"
enum_decl     : "enum" IDENT "{" IDENT { "," IDENT } [ "," ] "}"

type          : func_type | ( base_type | "(" func_type ")" ) [ "?" ] { "[" [ INT ] "]" [ "?" ] }
func_type     : "func" "(" [ type { "," type } ] ")" [ "->" result ]
base_type     : "int" | "float" | "bool" | "string" | "char" | type_name
type_name     : IDENT [ type_args ]
type_args     : "<" type { "," type } ">"

block         : "{" { statement } "}"

statement     : var_decl ";"
              | const_decl
              | if_stmt
              | while_stmt
              | for_stmt
              | switch_stmt
              | return_stmt
              | "break" ";"
              | "continue" ";"
              | "throw" expression ";"
              | try_stmt
              | block
              | expression ";"

var_decl      : type IDENT [ "=" expression ] | "var" IDENT "=" expression
const_decl    : "const" ( type | "var" ) IDENT "=" expression ";"
if_stmt       : "if" "(" expression ")" block { "elif" "(" expression ")" block } [ "else" block ]
while_stmt    : "while" "(" expression ")" block
for_stmt      : "for" "(" [ var_decl | expression ] ";" [ expression ] ";" [ expression ] ")" block
              | "for" "(" ( type | "var" ) IDENT "in" expression ")" block
switch_stmt   : "switch" "(" expression ")" "{" { case_label ":" block } "}"
case_label    : "case" expression { "," expression } | "default"
return_stmt   : "return" [ expression ] ";"
try_stmt      : "try" block { "catch" "(" type IDENT ")" block } [ "finally" block ]

expression    : assignment
assignment    : coalesce [ ( "=" | "+=" | "-=" | "*=" | "/=" | "&=" | "|=" | "^=" | "<<=" | ">>=" ) assignment ]
coalesce      : logic_or [ "??" coalesce ]
logic_or      : logic_and { "||" logic_and }
logic_and     : equality  { "&&" equality }
equality      : comparison { ( "==" | "!=" ) comparison }
comparison    : bit_or { ( "<" | ">" | "<=" | ">=" ) bit_or }
bit_or        : bit_xor { "|" bit_xor }
bit_xor       : bit_and { "^" bit_and }
bit_and       : shift { "&" shift }
shift         : term { ( "<<" | ">>" ) term }
term          : factor { ( "+" | "-" ) factor }
factor        : unary { ( "*" | "/" | "%" ) unary }
unary         : ( "-" | "!" | "~" ) unary | lambda | postfix
lambda        : "(" [ lambda_param { "," lambda_param } ] ")" "=>" ( expression | block )
lambda_param  : [ type ] IDENT
postfix       : primary { [ type_args ] "(" [ arguments ] ")" | "[" expression "]" | ( "." | "?." ) IDENT [ "(" [ arguments ] ")" ] | "++" | "--" }
arguments     : expression { "," expression }
primary       : INT | FLOAT | STRING | CHAR | template | array_literal | "true" | "false" | "null"
              | IDENT | class_literal | "new" IDENT [ type_args ] "(" [ arguments ] ")"
              | "super" [ "." IDENT ] "(" [ arguments ] ")"
              | switch_expr | "(" expression ")"
class_literal : IDENT [ type_args ] "{" [ IDENT ":" expression { "," IDENT ":" expression } ] "}"
array_literal : "[" [ expression { "," expression } ] "]"
switch_expr   : "switch" "(" expression ")" "{" switch_arm { "," switch_arm } [ "," ] "}"
switch_arm    : case_label ":" expression
template      : "`" { TEMPLATE_TEXT | "${" expression "}" } "`"
```

## Tokens

```text
  - Spaces, tabs and line breaks only separate tokens. // starts a comment to the end of the line, /* */ is a block
    comment and does not nest. A byte order mark at the start of a file is skipped.
  - IDENT starts with an ASCII letter, _ or any character outside ASCII, and continues with those and ASCII digits. A name
    must be valid UTF-8. Names are case sensitive.
  - INT is decimal digits, or 0x followed by 1 to 16 hexadecimal digits, or 0b followed by 1 to 64 binary digits (the x
    and b are lower case). A decimal literal must fit in int. A hexadecimal or binary literal is a 64-bit pattern, so
    0xFFFFFFFFFFFFFFFF is -1 and 0x8000000000000000 is the smallest int. A missing digit, a digit of another base and too
    many digits are errors.
  - FLOAT is digits, a point and digits (1.5): there is no exponent, and neither side of the point may be left out. A
    literal too large for a float is an error; one too small rounds towards zero.
  - STRING is in double quotes and CHAR in single quotes; neither may contain a line break. A CHAR is exactly one
    character. Their escapes are \n \t \r \0 \\ \" \' and \u{X}. \u{X} is the character with that code point: 1 to 6
    hexadecimal digits, at most 10FFFF and not a surrogate (D800 to DFFF). The text of a literal must be valid UTF-8.
  - A template is in backquotes and may span lines. ${ starts an expression; a $ not followed by { is itself. Its escapes
    are \n \t \r \0 \\ \` \$ and \u{X}.
  - A string cannot hold U+0000, so \0, \u{0} and a zero byte are errors in a STRING or a template; '\0' is a CHAR.
```

## Reserved words

```text
  - Keywords, which can never be names:
      abstract bool break case catch char class const constructor continue default elif else enum export extends extern
      false final finally float for func if implements import in int interface new null override private protected public
      return static string struct super switch throw true try var void while
  - 'this' is the object inside a method or constructor. It is used like a name but cannot be declared.
  - Contextual keywords, which are ordinary names everywhere else:
      as      between the two names of an import: { name as other }
      from    after the braces of an import
      test    at the top level, before a string literal: a test block
  - Built-in names that cannot be declared again as a function, variable, parameter, class, enum or imported name (they
    can name a field or a method): gc indexOf input len memoryUsed pop print push repeat substring toFloat toInt toString
    toUpper toLower
  - Every other built-in and core library name may be declared again, and the declaration hides the built-in one.
```

## Notes

```text
  - Where a statement can be both a declaration and an expression, it is a declaration when it starts with a type and a
    name follows: Point p, Point[] ps, Box<int>? b. A statement that starts with switch is the statement form, and one
    that starts with { is a block.
  - The left side of an assignment and the operand of ++ and -- must be a name, a field reached with '.' or an element
    a[i]. There is no prefix ++ or --, no unary + and no conditional operator ?:.
  - & | ^ ~ << >> and their compound forms work only on int. >> keeps the sign. They bind tighter than comparisons, unlike
    in C: a & b == c is (a & b) == c. A shift count outside 0 to 63 throws "shift count out of range".
  - default comes last in a switch, so there is at most one.
  - Type arguments of a call can only follow a plain name, not a method, an element or the result of a call.
  - An array length is an INT above zero. return belongs in a function, method, constructor or lambda, and break and
    continue in a loop.
  - Any expression of a function type can be called: a variable, a field, an element xs[0](1) or a returned function
    make()(1). An object's method and a function field cannot share a name, and '?.' does not call a function field.
  - A modifier may be written only once. A class cannot be both abstract and final. On a method, abstract excludes final,
    and static excludes override, final and abstract. A method has a body unless it is abstract, when it ends with ';'.
    Fields take only final and static; constructors and interface methods take neither these nor override or abstract,
    and interface methods take no access either. A struct cannot be abstract, final or extend anything.
```

## Text

```text
  - A string is a sequence of characters (Unicode code points) stored as UTF-8, and is always valid: input that is not is
    repaired with U+FFFD. len, s[i], substring and indexOf count characters, s.byteLen() counts bytes. s[i] reads one
    character as a char and is read-only. + joins two strings, += appends. == != < > <= >= compare by code point.
  - A template is always a string: each ${expression} is converted to text, so `n = ${n}` works for any printable type.
```

## Arrays and lists

```text
  - int[3] is a fixed-length array, int[] a list that grows with push and shrinks with pop. The leftmost bracket is the
    outermost: int[2][] is an array of two lists. Arrays and lists are references: int[] b = a; and passing one to a
    function share the same data. == does not compare them.
  - The type of [ ... ] comes from where it is used: int[3] a = [1, 2, 3]; is an array, int[] a = [1, 2, 3]; a list, and
    float[] f = [1, 2.5]; converts each element. Without a declared type it is a list of the first element's type.
  - An index out of range and pop on an empty list are runtime errors.
```

## Built-in functions

```text
  - print(values...) writes its arguments one after another, with nothing between them, and ends the line. input() ->
    string reads a line.
  - toString(x) -> string is what print writes for x. toInt(s) -> int and toFloat(s) -> float read a number and throw
    when the string is not one.
  - gc() runs the garbage collector; memoryUsed() -> int is the number of bytes of the heap in use.
  - substring(s, start, count), indexOf(s, needle) (-1 if absent), repeat(s, times), toUpper(s) and toLower(s).
  - contains(s, needle), startsWith(s, prefix), endsWith(s, suffix), trim(s) (removes Unicode white space at both ends),
    replace(s, old, new) (every non-overlapping occurrence from the left; an empty old changes nothing), split(s,
    separator) (a string[]; adjacent separators give empty elements, an empty separator splits into characters, an empty s
    gives one empty element) and join(parts, separator).
  - toUpper and toLower map each character on its own (no context rules, so toLower("ΣΑΣ") is "σασ"). Only the characters
    U+0000 to U+024F (Basic Latin, Latin-1, Latin Extended-A and B), U+1E00 to U+1EFF (Latin Extended Additional), U+0370
    to U+03FF (Greek), U+0400 to U+04FF (Cyrillic) and U+0530 to U+058F (Armenian) change. Other characters, and those
    whose mapping is more than one character (such as ß in toUpper), stay as they are.
  - charFromCodePoint(n) -> char throws when n is not a Unicode scalar value (negative, above 0x10FFFF or a surrogate).
  - assert(condition), assertEqual(expected, actual), assertNotEqual(a, b) and fail(message): see "Core library".
```

## Built-in methods

```text
  - Built-in functions are not methods and methods are not functions: trim(s), not s.trim(); xs.push(1), not push(xs, 1).
  - String, array and list: len(). String: byteLen(). '?.' also works with these two on a value that may be null.
  - List: push(x), pop().
  - Array and list: contains(x), indexOf(x), sort(), sortBy(compare), map(f), filter(f), reduce(initial, f), forEach(f).
  - int, float, bool, char, string and enums: compareTo(y) (negative, zero or positive; a NaN float orders last and equals
    itself), equals(y), hashCode(), toString().
  - int: wrappingAdd(y), wrappingSub(y), wrappingMul(y), wrappingNeg(), shiftRightUnsigned(n), rotateLeft(n),
    rotateRight(n) (count modulo 64) and bitCount(). shiftRightUnsigned throws "shift count out of range" outside 0 to 63.
  - char: isLetter(), isDigit(), isWhitespace(), isUpper(), isLower() and codePoint() (an int). isLetter, isUpper and
    isLower know the letters of the blocks listed for toUpper and toLower and are false outside them; a titlecase letter
    such as \u{1C5} is neither upper nor lower case. isDigit is true for every Unicode decimal digit and isWhitespace for
    every Unicode white space character.
```

## Errors

```text
  - throw takes a string or an object of any class. try needs a catch, a finally or both. Each catch names the type it
    handles (string, or a class which also handles its subclasses); the first clause that fits takes the error, and an
    error that fits none keeps travelling outwards. A clause that an earlier one already covers is an error. Runtime
    errors are always strings. An uncaught object ends the program with "runtime error: uncaught <class>".
  - Runtime errors (index out of range, division by zero, toInt("abc"), substring out of range, pop from an empty
    list, ...) are thrown the same way and can be caught. An error nobody catches ends the program with
    "runtime error: message" and exit code 1.
  - A finally block runs on every way out of its try: normal end, catch, return, break, continue and errors. It cannot
    itself return, break or continue out of the block.
```

## Constants, classes and enums

```text
  - const needs a value and cannot be assigned again. It is shallow: const int[] xs still lets xs.push(1).
  - A class holds fields and methods; this is explicit. Point { x: 1 } builds an object, omitted fields are zero values.
    Classes are references, like arrays. A class value is never null unless its type is written with a ?.
  - T? is a value that may be null (Node?, int?, string?, int[]?; Node?[] is a list whose elements may be null). T never
    is. A T? is read with ?. (a?.b is null when a is), with ?? (a ?? b is b when a is null) or after a check:
    inside if (x != null), while (x != null), after if (x == null) { return; }, and in the right side of && and ||
    the variable x counts as T. This works for local variables and parameters, and for top-level variables until a
    function is called. It stops at any assignment to x that may store null. Nothing else (fields, list elements)
    is narrowed: copy it into a variable first. null can only be assigned to a T?; T? can only be compared with null.
  - A variable of class type must be given a value (Node n = ...). A field of class type must be listed in a class
    literal or set in every constructor. Node?[3] holds three nulls, Node[3] is an error.
  - A global read inside a function before its declaration has run throws a catchable error.
  - Integer arithmetic that does not fit in 64 bits (including -x and x / -1 for the smallest int) throws the
    catchable error 'integer overflow'. Runaway recursion throws 'stack overflow'.
  - When memory cannot be allocated even after a collection, the operation throws the catchable error 'out of memory';
    the program can go on once it drops references. A list is left as it was by a push that fails; a Map or Set whose
    put or add ran out of memory is left in no particular state. The environment variable NL_HEAP_LIMIT=<bytes> makes
    a program treat that many live bytes as all the memory there is.
  - print, toString and ${ } write an object through its own public func toString() -> string; without one it is an
    error. A T? prints as null when it is null.
  - An enum is a list of names; Color.Red is a value of type Color. Values can be compared with == and != and printed
    by name, and have the common methods (compareTo, equals, hashCode, toString). There are no numbers and no <, and
    arrays of them are not printed. An enum variable starts as its first name.
  - switch compares one value with the expressions of each case from the top and runs the first case that is equal; the
    value is evaluated once. It works on int, char, string, bool and enums, and a case may be any expression of that
    type. There is no fall-through: only the chosen block runs. A switch on an enum without 'default' must name every
    value. A switch statement gives no value.
  - Members are private by default: only the class's own methods may use them, and that includes class literals.
    public opens a member to everyone. protected also opens a member to subclasses.
  - A class with a constructor is created with new Point(1, 2) and never with a literal; a class without one is created
    with a literal and never with new. The constructor has no result type and its access defaults to private like any
    member, so write public constructor.
  - A class extends one class and implements any number of interfaces. The fields of the base come first in the object;
    protected members are open to subclasses. A method that exists in a base class must be written with override, with
    the same parameters and result type and the same or wider visibility. Methods are virtual: a call runs the method of
    the object's real class. super.name(args) calls the base class version, and a constructor of a class whose base has
    a constructor starts with super(args). An interface lists public method signatures only; a class that implements it
    needs a public method of the same name and signature for each of them. A subclass can be used where its base class or
    any implemented interface is expected; arrays of them are not interchangeable (Dog[] is not Animal[]).
  - switch as an expression: var s = switch (n) { case 1: "one", case 2, 3: "few", default: "many" }; Each arm is an
    expression, arms are separated by commas, and 'default' must be last. It must be complete: a 'default', or every
    name of an enum. The arms must have one type; the type a declaration, parameter or return asks for is used when
    there is one (Shape s = switch (k) { case 1: Square {...}, default: Triangle {...} }).
  - abstract class: cannot be created; abstract func name(...) -> T; has no body and must be overridden (with
    override) by every class that is not abstract. final class cannot be extended, final func cannot be overridden, a
    final field can only be set in a constructor or a class literal.
  - static: static int count = 0; belongs to the class, read and set as Class.count (also through a subclass name).
    static func make() -> T is called as Class.make(...), has no this, and may use private members of its class.
    A static field with a class type needs a value.
  - A class may have several constructors; new Point(...) picks the one whose parameters fit the arguments (an exact
    match wins, int fits float), and two that fit equally are an error. There is no this(...) call between them.
  - An interface may extend any number of interfaces (interface C extends A, B); implementing C means implementing the
    methods of all three.
  - struct is a value type. Point q = p; copies; so do passing, returning and storing in a field, array or list, where
    the struct sits inline instead of behind a pointer. A struct has fields, methods, constructors and static members
    and may implement interfaces, but cannot extend or be extended, and cannot contain itself (use Point? for that).
    A change made through this (p.moveBy(1)) changes the variable it was called on. == and != compare field by field;
    the fields must be numbers, bool, char, string, enums, other structs or class references. Point? is a struct that
    may be null. Converting a struct to an interface copies it into a heap object. A struct is zero-valued when
    declared without a value (unless a field is a class reference, which has no zero), and a const struct cannot have
    a field changed. A struct takes 8 bytes for its type tag plus 8 per field.
```

## Modules

```text
  - import { a, b as c } from "path"; names what another module exports. A path that starts with ./ or ../ is a file,
    relative to the importing one, and ends in .nl; any other is a standard library module: std/io, std/math, std/os,
    std/random or std/time. With 'as' only the new name is declared.
  - func, class, struct, interface, enum, const and extern func can be exported. An imported name is not exported on.
  - A module is loaded once however often it is imported; an import cycle is an error.
  - Statements may appear at the top level only in the main file; other files hold imports, declarations and variable or
    constant declarations.
  - extern func declares a C function the linker resolves; it is meant for the standard library. It takes and returns only
    int, float and string, or returns nothing.
    A returned string is copied and repaired like input; a null pointer is an error.
```

## Function values and var

```text
  - func(int, string) -> bool is the type of a function; without '->' (or with -> void) it returns nothing. The result
    type takes everything after the arrow: func() -> int? returns int?, func() -> func(int) -> int returns a function.
    A function type that is itself nullable or an array element is parenthesized: (func(int) -> int)?,
    (func(int) -> int)[]. 'func' followed by '(' is a type, 'func' followed by a name declares a function.
  - The name of a top-level function is a value of its function type; built-in and generic functions and methods are not
    values. One function type is assignable to another only when parameters and result are exactly equal (no int to
    float, no subclass). A function value is null only if its type is nullable, has no default and cannot be compared
    with == or !=, except with null, or printed.
  - (x) => x * 2 and () => { ... } are lambdas. A '(' starts one when its matching ')' is followed by '=>'; otherwise it
    groups an expression. A '{' after '=>' is always a block body. An expression body reaches as far to the right as it
    can, and a lambda may stand where any operand may. To call a lambda at once, put it in parentheses: ((x) => x)(1).
  - A lambda takes unwritten parameter types from the function type expected where it stands (declaration, assignment,
    argument, return, field); with no such type they must be written. Its result type is the expected one, or else what
    its body gives. In a generic call the arguments are read from left to right: the earlier ones must fix the type
    parameters that a lambda's unwritten parameters use, and its result may fix the rest.
  - A variable that a lambda captures and assigns is never known to be non-null: copy it to a local and check that.
    A lambda body starts with nothing known to be non-null.
  - A lambda captures the local variables and parameters of the enclosing code by reference: both sides see every
    change. The variable of a for-in loop is new in every iteration, that of a C-style for is one variable for the
    whole loop. A lambda may use 'this' of a class but not 'this' of a struct. To call itself, a lambda uses a variable
    that already holds a function: func(int) -> int f = (int n) => n; f = (int n) => { ... f(n - 1) ... };
  - var takes its type from the value: var n = 5; is an int. It needs a value, which cannot be null or empty [].
```

## Defaults

```text
  - A variable declared without a value holds the zero value of its type: 0, 0.0, false, "", '\0'.
```

## Program structure

```text
  - Statements outside functions run top to bottom when the program starts.
  - Functions may be called before they are declared; variables may be used only after their declaration.
```

## Scopes

```text
  - File: names declared outside functions are visible in the whole file.
  - Function and block: a name is visible from its declaration to the end of the enclosing { }.
  - A for-loop variable lives only inside the loop.
  - A name may not be declared again while an outer declaration of it is visible (no shadowing),
    including function parameters versus file-level variables.
```

## Generics

```text
  - Functions, classes, structs and interfaces may have type parameters. Methods may not. A type parameter cannot be empty
    or repeated, or be named like a type.
  - In a type and after new, a '<' after a name always starts type arguments. In an expression it does only when the types
    up to the matching '>' are followed by '(' (a call) or by '{' and a field list (a class literal); otherwise it is a
    comparison, so a < b > (c) with b a name is a call of a with type argument b. A statement starting with
    Name<types> name is a declaration. '>>', '>=' and '>>=' that close type arguments are split: Box<Box<int>> works.
  - The type arguments of a function are inferred from its arguments or written: first(xs), empty<int>(). They are not
    inferred from the type arguments of a generic class argument: write size<string, int>(m). The type arguments of a type
    are always written: Box<int>, new Box<int>(1), Box<int> { value: 1 }. Box<int> and Box<string> are different types.
  - A value of a type parameter can be copied, passed, returned, stored in an array, list or T?, and compared with == and
    !=. Anything else needs a bound: <T extends Comparable<T>> gives T the members of that one interface, and each type
    argument must implement it. A bound may mention any type parameter of its list.
  - A generic may extend or implement a generic type (class IntBox extends Box<int>). Static members exist once per
    instantiation (Box<int> and Box<string> each have their own made). They are written Box.made, can only be used inside
    the class and its subclasses, and cannot use the type parameters.
  - Instantiations that nest more than 32 deep are an error.
```

## Limits

```text
  - Blocks, expressions and types may nest 500 deep. Every operator, call, index and '.' of a chain counts as a level,
    as in a + b + c or x.f().f(). Deeper code is the error 'the code is nested too deeply'.
  - A file imported by path must have the .nl extension, also when it is a symbolic link to another file. A chain of
    imports may be 500 files long; a longer one is the error 'imports are nested too deeply'.
```

## Math (import from "std/math")

```text
  - The constants PI and E.
  - sqrt(x), pow(base, exponent), sin(x), cos(x), tan(x), exp(x), log(x), floor(x), ceil(x), round(x), abs(x), min(a, b)
    and max(a, b) take and give float.
  - absInt(x), minInt(a, b), maxInt(a, b), sign(x) and powInt(base, exponent) (throws for a negative exponent) take and
    give int.
```

## Files (import from "std/io")

```text
  - readFile(path) -> string, writeFile(path, text), appendFile(path, text), exists(path) -> bool and removeFile(path).
  - File.open(path, mode) with mode "r", "w" or "a" gives a File with readLine() -> string? (null at the end, without the
    line break), readAll() -> string, write(text), writeLine(text) and close(). A second close does nothing.
  - Every failure, including use of a closed file, throws an IoError with a message.
  - Nothing closes a file for you. Open it before the try, so finally never sees a file that failed to open:
      File file = File.open(path, "r");
      try { print(file.readAll()); }
      finally { file.close(); }
```

## Process (import from "std/os")

```text
  - args() -> string[] is the program's arguments without its name: what follows -- in nickel file.nl -- a b, or what a
    built executable was given.
  - env(name) -> string? is an environment variable, null when it is not set.
  - exit(code) ends the program at once: printed output is flushed and no finally block runs.
  - Arguments and environment values that are not valid UTF-8 are repaired like input.
```

## Time (import from "std/time")

```text
  - nowMillis() -> int is Unix time in milliseconds. It follows the system clock, which can be set back.
  - monotonicNanos() -> int never goes back. Its origin is arbitrary, so only differences mean anything.
  - sleep(ms) waits at least that many milliseconds; zero or less returns at once.
```

## Random numbers (import from "std/random")

```text
  - new Random(seed) gives the same sequence for the same int seed on every platform (xoshiro256** seeded through
    splitmix64). Random.create() is seeded from the clock. Not for secrets: the sequence is predictable.
  - r.nextInt(max) is in [0, max) and throws for max <= 0. r.nextRange(low, high) includes both ends and throws when
    low > high. r.nextFloat() is in [0, 1). r.nextBool().
  - shuffle(r, xs) puts a list in random order, in place. It is a function, since methods cannot be generic.
```

## Core library

```text
  - Built into every program, with no import. A declaration of your own with the name of a core class, function or
    interface hides it. The list methods are not names of their own, so a user's func sort does not affect xs.sort().
  - Its names are Comparable, Hashable, Stringable, Map, Set, Entry, AssertionError, assert, assertEqual, assertNotEqual
    and fail.
  - interface Comparable<T> { compareTo(T other) -> int }, interface Hashable<T> { hashCode() -> int,
    equals(T other) -> bool } and interface Stringable { toString() -> string }. int, float, bool, char, string and enums
    satisfy all three; classes and structs write implements.
  - Arrays and lists: xs.contains(x) and xs.indexOf(x) (-1 if absent) use ==, so classes compare by identity. xs.sort()
    sorts in place and is stable; the elements must be Comparable.
  - They also take functions: xs.map(f) and xs.filter(f) give a new list, xs.reduce(initial, f) folds from the left
    with f(result, x), xs.forEach(f) calls f on every element, and xs.sortBy(compare) sorts like sort, in the order of
    compare(a, b) (negative, zero or positive). If compare throws, the elements are left in no particular state.
  - new Map<K, V>(), with K Hashable: put(key, value), get(key) -> V?, has(key) -> bool, remove(key) -> bool, len(), clear(),
    keys() -> K[], values() -> V[], entries() -> Entry<K, V>[] (a struct with the fields key and value).
  - new Set<T>(), with T Hashable: add(item) -> bool (false if already there), has(item) -> bool, remove(item) -> bool, len(),
    clear(), items() -> T[].
  - Map and Set list their contents in insertion order.
  - assert(condition), assertEqual(expected, actual), assertNotEqual(a, b) and fail(message) throw an AssertionError,
    which has a message and prints as it. The comparisons use ==. assertEqual shows both values when their type is
    Stringable and otherwise says that they differ; in a generic function, T needs the bound for them to be shown.
```

## Formatting

```text
  - Rewrites .nl files in place; folders are searched recursively. Only whitespace between tokens changes, so the syntax
    tree stays the same and comments are kept. A file that does not parse is reported and left alone.
  - --check rewrites nothing and lists the files that would change, --stdout prints one file, and '-' formats standard
    input to standard output. The exit code is 1 when --check lists a file or a file fails, 2 for a usage error.
  - Options come from the .editorconfig files going up from the file (the current folder for standard input) until one
    with root = true; the nearer file wins. Read sections: [*], [**], [*.nl] and [*.{nl,txt}]. Keys and defaults:
    indent_style (space; or tab), indent_size (4), tab_width (the width of a tab), max_line_length (120; or off),
    end_of_line (lf; or crlf), insert_final_newline (true), trim_trailing_whitespace (true) and nickel_brace_style
    (same_line; or next_line).
```

## Running tests

```text
  - test "name" { ... } is a test block: a function with no parameters and no result that sees the declarations of its
    file and its imports. It may appear only at the top level of a file named *.test.nl, and the names in a file are
    unique string literals. 'test' is not reserved: it starts a block only at the top level when a string literal
    follows, so it can still name a variable, function or type. A *.test.nl file cannot be imported and is not run by
    'nickel file.test.nl'; 'nickel test' runs it.
  - Runs the given *.test.nl files and those found recursively in the given folders (no argument: the current folder).
    --filter text runs only the tests whose name contains the text.
  - A test passes when its block ends without an error. The output is "PASS name" or "FAIL name: message" for each test
    and then "N passed, M failed". The exit code is 1 when anything failed and 2 for a usage error; finding no tests is
    not an error.
```
