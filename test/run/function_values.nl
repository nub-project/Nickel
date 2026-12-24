extern func llabs(int x) -> int;

func add(int a, int b) -> int { return a + b; }
func sub(int a, int b) -> int { return a - b; }
func double(int x) -> int { return x * 2; }
func square(int x) -> int { return x * x; }
func half(float x) -> float { return x / 2.0; }
func shout(string s) { print(s + "!"); }
func greet(string s) -> string { return "hello " + s; }
func fail(int x) -> int { throw `failed on ${x}`; }

struct Point { public int x; public int y; }
func mirror(Point p) -> Point { return Point { x: p.y, y: p.x }; }

func pick(bool twice) -> func(int) -> int {
    if (twice) { return double; }
    return square;
}
func chooser() -> func(bool) -> func(int) -> int { return pick; }
func apply<T, R>(T x, func(T) -> R f) -> R { return f(x); }

class Box<T> { public T value; }
class Button {
    public (func(string))? onClick;
    public func(int) -> int scale;
    public constructor(func(int) -> int scale) { this.scale = scale; }
    public func click(int n) -> int { return this.scale(n); }
}
struct Op { public string name; public func(int, int) -> int run; }
class Tools { public static func(int) -> int shared = double; }
class Early {
    public func(int) -> int f;
    public constructor() { print(this.f(1)); this.f = double; }
}

func(int) -> int current = double;
(func(int) -> int)? maybe = null;
func useGlobal(int x) -> int { return current(x); }

// a dispatch table
Map<string, func(int, int) -> int> ops = new Map<string, func(int, int) -> int>();
ops.put("add", add);
ops.put("sub", sub);
for (var name in ops.keys()) {
    var op = ops.get(name);
    if (op != null) { print(name, " ", op(10, 4)); }
}
print((ops.get("missing") ?? sub)(1, 5));

// functions returning functions
print(pick(true)(7), " ", pick(false)(7), " ", chooser()(false)(9));

// lists
(func(int) -> int)[] steps = [double, square];
steps.push(pick(true));
int value = 3;
for (var step in steps) { value = step(value); }
print(value, " ", steps[1](5), " ", steps.pop()(21), " ", steps.len());

// locals, globals, parameters and results of other types
func(float) -> float halve = half;
print(halve(5), " ", apply(3, double), " ", apply("you", greet));
var say = shout;
say("hey");
var turn = mirror;
Point p = turn(Point { x: 1, y: 2 });
print(p.x, " ", p.y);
func(int) -> int absolute = llabs;
print(absolute(-12));
print(useGlobal(4));
current = square;
print(useGlobal(4));

// nullable values
print(maybe == null);
maybe = square;
if (maybe != null) { print(maybe(6)); }

// fields
Button button = new Button(square);
var click = button.onClick;
print(click == null, " ", button.click(3), " ", button.scale(4));
button.onClick = shout;
var again = button.onClick;
if (again != null) { again("clicked"); }
Op op = Op { name: "add", run: add };
Op[] table = [op, Op { name: "sub", run: sub }];
for (var row in table) { print(row.name, " ", row.run(8, 3)); }
print(Tools.shared(11));

// type arguments
Box<func(int) -> int> boxed = Box<func(int) -> int> { value: square };
print(boxed.value(8));

// errors pass through a call of a value
try { print(apply(2, fail)); } catch (string e) { print(e); }
try { Early early = new Early(); } catch (string e) { print(e); }

// function values survive collections
Map<string, func(int) -> int> kept = new Map<string, func(int) -> int>();
for (int i = 0; i < 40; i++) { kept.put(`f${i}`, pick(i % 2 == 0)); }
gc();
int total = 0;
for (var f in kept.values()) { total += f(3); }
print(total);
