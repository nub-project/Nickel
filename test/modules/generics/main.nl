import { first, swap, second, repeatInto, Pair } from "./util.nl";

func local<T>(T[] xs) -> T { return first(xs); }

class Item { public string name; }

print(first([1, 2]), " ", first(["s", "t"]), " ", second([1, 2]), " ", second(["s", "t"]));
Pair[] pairs = [Pair { a: 1, b: 2 }, Pair { a: 3, b: 4 }];
print(second(pairs).a, " ", local(swap(pairs[0], pairs[1])).b);
Item[] items = [Item { name: "x" }, Item { name: "y" }];
print(local(items).name, " ", swap(items[0], items[1])[0].name);
int[] out = [];
print(repeatInto(7, 2, out), " ", out);
