func double(int x) -> int { return x * 2; }
func half(int x) -> float { return x / 2.0; }
func say(string s) { print(s); }
func apply<T, R>(T x, func(T) -> R f) -> R { return f(x); }
func twice<T>(T x, func(T) -> T f) -> T {
    func(T) -> T g = f;
    return g(f(x));
}
func pick() -> func(int) -> int { return double; }
func unbox(Box<int> b) -> Box<int> { return b; }
func useParam(func(int) -> int f) -> int { return f(1); }

class Box<T> { public T value; }

class Holder<T> {
    public func(T) -> T run;
    public (func(string))? log;
    public constructor(func(T) -> T run) { this.run = run; }
    public func go(T x) -> T { return this.run(x); }
}

struct Op { public func(int) -> int apply; }
class Tools { public static func(int) -> int shared = double; }

// a function is a value of its function type
func(int) -> int f = double;
var inferred = half;
const func(string) out = say;

// assignment with exactly equal types
f = pick();
func(int) -> float h = inferred;
(func(int) -> int)? maybe = null;
maybe = f;
(func(int) -> int)[] table = [double, f];
table.push(pick());
func() -> func(int) -> int factory = pick;

// calls through every kind of value
int a = f(1);
float b = h(a);
out("x");
int c = table[0](a) + pick()(2) + factory()(3) + (f)(4) + useParam(double);
var holder = new Holder<int>(double);
int d = holder.run(c) + holder.go(1) + Tools.shared(2);
Op op = Op { apply: double };
d = op.apply(d);
Box<int> box = Box<int> { value: 1 };
func(Box<int>) -> Box<int> boxer = unbox;
box = boxer(box);

// a nullable function is called after a null check
if (maybe != null) { a = maybe(a); }
if (holder.log == null) { say("no log"); }
var log = holder.log;
if (log != null) { log("y"); }
bool missing = maybe == null;

// generic inference from named functions
int e = apply(5, double);
float g = apply(5, half);
int i = twice(1, double);
Box<int> j = twice(box, unbox);
int k = apply<int, int>(5, double);

// function types as type arguments, and fallbacks
Box<func(int) -> int> boxed = Box<func(int) -> int> { value: double };
int m = boxed.value(1) + unwrap<func(int) -> int>(boxed)(2);
Map<string, func(int) -> int> ops = new Map<string, func(int) -> int>();
ops.put("double", double);
func unwrap<T>(Box<T> wrapped) -> T { return wrapped.value; }
func(int) -> int chosen = maybe ?? double;
