import { Cell, Pair, Container, Stack, fill } from "./shapes.nl";

class Point { public int x; }

Cell<int> a = new Cell<int>(4);
Cell<Point> p = new Cell<Point>(Point { x: 8 });
print(a.get(), " ", p.get().x, " ", a.total(), " ", p.total());

Container<int> c = new Stack<int>();
fill(c, 3);
print(c.size());
Stack<string> names = new Stack<string>();
names.add("local");
print(names.top());

Pair<string, int>[] pairs = [];
pairs.push(Pair<string, int> { first: "a", second: 1 });
pairs.push(Pair<string, int> { first: "b", second: 2 });
print(pairs[1].first, pairs[1].second, " ", pairs[0] == pairs[1]);
