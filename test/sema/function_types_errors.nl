func double(int x) -> int { return x * 2; }
func half(int x) -> float { return x / 2.0; }
func wide(float x) -> int { return 1; }
func say(string s) { print(s); }
func first<T>(T x) -> T { return x; }
func apply<T, R>(T x, func(T) -> R f) -> R { return f(x); }

class Base {}
class Child extends Base {}
func child() -> Child { return Child {}; }

class Holder {
    public func(int) -> int run;
    public (func(int) -> int)? later;
    private (func(int) -> int)? hidden;
    public int count;
    public static func(int) -> int shared = double;
}

// a function is a value only of its own type
int n = double;
var p = print;
var q = first;
var r = missing;
double = half;

// parameter and result types must be exactly equal
func(int) -> float a = double;
func(float) -> int b = double;
func(int) -> int c = wide;
func() -> Base d = child;
func(int) f = double;

// calls are checked like direct calls
func(int) -> int g = double;
g("s");
g(1, 2);
string s = g(1);
g<int>(1);
n(1);
double(1)(2);
(func(int) -> int)[] table = [double];
table[0]("s");
func pick() -> func(int) -> int { return double; }
pick()();
func take(func(int) -> int h) { h(true); }
Holder holder = Holder { run: double };
holder.run("s");
holder.count(1);
holder.nothing(1);
holder.hidden(1);
Holder.shared("s");
Holder? gone = null;
gone.run(1);
gone?.run(1);
int v = say("x");

// function values cannot be compared
bool same = g == double;
bool other = g != g;

// null only for a nullable type
func(int) -> int e = null;
func(int) -> int noValue;
Holder empty = Holder {};
bool never = g == null;
(func(int) -> int)? maybe = null;
maybe(1);
holder.later(1);
g = maybe;

// text
print(g);
string t = `${g}`;

// generic inference
apply("s", double);
int w = apply(1, half);
apply("s", say);
apply(1, 2);
