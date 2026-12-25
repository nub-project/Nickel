/* A block comment /* does not nest. */
import { twice, Shape, Square, Base, Pair, Named, Color, LIMIT as limit, MASK, abort, fabs } from "./lib.nl";
import { PI } from "std/math";

interface Loud<T extends Named<T>> extends Stringable
{
    func shout(int times) -> string;
}

class Thing extends Base implements Named<string>, Stringable
{
    private int hidden;
    protected string label;

    public func name(string prefix) -> string
    {
        return prefix + "thing";
    }

    public func touch() -> void
    {
        return;
    }

    public func toString() -> string
    {
        return "Thing";
    }
}

class Parent
{
    public func hello(int n) -> int { return n; }
}

class Child extends Parent
{
    public override func hello(int n) -> int
    {
        return super.hello(n) + 1;
    }

    public static func create() -> Child
    {
        return Child {};
    }
}

struct Named2 implements Stringable
{
    public int value;

    public func toString() -> string { return `${this.value}`; }
}

enum Empty
{
    Only
}

func identity<T>(T x) -> T
{
    return x;
}

func nothing() -> void
{
}

func apply(func(int) -> int f, int x) -> int
{
    return f(x);
}

int declared;
int[] list = [1, 2, 3];
int[0x2] fixed = [4, 5];
int[2][] nested;
Thing? maybe = null;
int?[]? holes = null;
func() -> void action = nothing;
func(int) -> int? wrap = (x) => x;
(func() -> void)? optional = null;
(func(int) -> int)[] functions = [(int x) => x + 1, twice];
var inferred = 1.5;
const string word = "a\tb\u{41}";
char letter = '\'';
bool flags = true && !false || null == null;

if (fabs(-1.0) < 0.0) { abort(); }
action();
maybe?.touch();
declared = 10;
declared += 1;
declared -= 1;
declared *= 6;
declared /= 2;
declared &= 0xFF;
declared |= 1;
declared ^= 2;
declared <<= 2;
declared >>= 1;
declared++;
declared--;
list[0]++;
print(declared, " ", -declared, " ", ~declared, " ", 7 % 3 - 1 + 2 * 3 / 1);
print(1 << 2 >> 1 & 3 ^ 4 | 8, " ", 1 < 2 != 2 > 3 == 1 <= 2, " ", 3 >= 4);
print(maybe?.name("a ") ?? "no thing", " ", maybe ?? Thing {});
print(holes?.len() ?? -1, " ", word, " ", letter, " ", flags, " ", inferred, " ", PI > 3.0);
print(functions[0](1), " ", apply((x) => { return x * 3; }, limit), " ", ((int x) => x)(MASK));
print(identity<int>(7), " ", identity("s"), " ", [1, 2].len(), " ", new Square(3).area(), " ", Square.kind, " ", Square.made);
Pair<int, Pair<int, int>> pair = Pair<int, Pair<int, int>> { first: 1, second: Pair<int, int> { first: 2, second: 3 } };
print(pair.second.first, " ", Child.create().hello(1), " ", Named2 { value: 4 }, " ", Color.Green, " ", Empty.Only, " ", `x${`y${declared}`}$`);

if (declared > 0) { print("if"); }
elif (declared < 0) { print("elif"); }
else { print("else"); }

while (true)
{
    declared++;
    if (declared % 2 == 0) { continue; }
    break;
}

for (int i = 0; i < 2; i++) { print(i); }
for (declared = 0; declared < 1;) { declared++; }
for (;;) { break; }
for (var x in list) { print(x); }
for (int x in fixed) { { print(x); } }

switch (declared)
{
    case 0, 1: { print("small"); }
    default: { print("big"); }
}
switch (declared) {}
string chosen = switch (Color.Red) { case Color.Red: "red", case Color.Green: "green", };
print(chosen, " ", switch (declared) { case 9: "nine", default: "other" });

try { throw "thrown"; }
catch (string e) { print(e); }
finally { print("finally"); }
try { print("plain"); }
finally {}
Pair<int, int>? none = null;
Map<string, int> map = new Map<string, int>();
map.put("k", 1);
print(none?.first, " ", map.get("k"));
