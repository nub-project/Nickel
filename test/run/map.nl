enum Color
{
    Red,
    Green,
    Blue
}

struct Point implements Hashable<Point>
{
    public int x;
    public int y;

    public func hashCode() -> int
    {
        return this.x * 31 + this.y;
    }

    public func equals(Point other) -> bool
    {
        return this.x == other.x && this.y == other.y;
    }
}

class Clash implements Hashable<Clash>
{
    public int id;

    public func hashCode() -> int
    {
        return 1;
    }

    public func equals(Clash other) -> bool
    {
        return this.id == other.id;
    }
}

Map<int, string> names = new Map<int, string>();
print(names.len(), " ", names.has(1), " ", names.get(1), " ", names.remove(1), " ", names.keys().len());
names.put(2, "two");
names.put(-7, "minus seven");
names.put(-9223372036854775807 - 1, "smallest");
names.put(0, "zero");
names.put(2, "deux");
print(names.len(), " ", names.get(2), " ", names.get(-7), " ", names.get(3), " ", names.get(-9223372036854775807 - 1));
for (Entry<int, string> e in names.entries()) { print(e.key, "=", e.value); }
print(names.remove(-7), " ", names.remove(-7), " ", names.has(-7), " ", names.len());
names.put(-7, "back");
for (string name in names.values()) { print(name); }
names.clear();
print(names.len(), " ", names.has(2), " ", names.entries().len());
names.put(5, "five");
print(names.len(), " ", names.get(5));

Map<string, int> words = new Map<string, int>();
string[] text = ["the", "cat", "sat", "on", "the", "mat", "the", "end"];
for (string word in text) { words.put(word, (words.get(word) ?? 0) + 1); }
for (Entry<string, int> e in words.entries()) { print(e.key, " ", e.value); }

Map<Point, int[]> points = new Map<Point, int[]>();
for (int i = 0; i < 20; i++) { points.put(Point { x: i, y: -i }, [i]); }
for (int i = 0; i < 20; i += 2) { points.remove(Point { x: i, y: -i }); }
int[]? three = points.get(Point { x: 3, y: -3 });
if (three != null) { print(points.len(), " ", three[0], " ", points.has(Point { x: 4, y: -4 })); }
for (Point p in points.keys()) { print(p.x, " ", p.y); }

Map<Clash, Color> clashes = new Map<Clash, Color>();
for (int i = 0; i < 6; i++) { clashes.put(Clash { id: i }, Color.Blue); }
print(clashes.remove(Clash { id: 3 }), " ", clashes.remove(Clash { id: 0 }), " ", clashes.remove(Clash { id: 5 }));
clashes.put(Clash { id: 1 }, Color.Green);
for (Entry<Clash, Color> e in clashes.entries()) { print(e.key.id, " ", e.value); }
print(clashes.get(Clash { id: 3 }));

Map<Color, int?> maybe = new Map<Color, int?>();
maybe.put(Color.Red, null);
maybe.put(Color.Blue, 4);
print(maybe.has(Color.Red), " ", maybe.get(Color.Red), " ", maybe.get(Color.Blue), " ", maybe.get(Color.Green));

Map<int, int> big = new Map<int, int>();
for (int i = 0; i < 100000; i++) { big.put(i * 1024, i); }
print(big.len(), " ", big.has(99999 * 1024), " ", big.has(1));
for (int i = 0; i < 100000; i++)
{
    if (i % 1000 != 0) { big.remove(i * 1024); }
}
print(big.len());
int[] left = big.values();
print(left[0], " ", left[1], " ", left[99]);
for (int i = 0; i < 100000; i++)
{
    big.put(-1, i);
    big.remove(-1);
}
for (int i = 1; i < 1000; i++) { big.put(i, i); }
int[] order = big.keys();
print(big.len(), " ", order[0], " ", order[99], " ", order[100], " ", order[1098]);
for (int key in order) { big.remove(key); }
print(big.len(), " ", big.keys().len());

Map<float, int> floats = new Map<float, int>();
float whole = 0.0;
for (int i = 0; i < 20000; i++)
{
    floats.put(whole, i);
    whole = whole + 1.0;
}
print(floats.len(), " ", floats.get(1023.0), " ", floats.has(0.5));
Map<int, int> high = new Map<int, int>();
for (int i = 0; i < 20000; i++) { high.put(i * 35184372088832, i); }
print(high.len(), " ", high.get(19999 * 35184372088832), " ", high.has(1));
