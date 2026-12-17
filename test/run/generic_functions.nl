class Box {
    public int value;
    public func get() -> int { return this.value; }
}

struct Pair {
    public int a;
    public int b;
}

func first<T>(T[] xs) -> T { return xs[0]; }

func swap<T>(T a, T b) -> T[] {
    T[] out = [];
    out.push(b);
    out.push(a);
    return out;
}

func last<T>(T[] xs) -> T { return first(swap(xs[0], xs[xs.len() - 1])); }

func countDown<T>(T item, int n, T[] out) -> int {
    if (n == 0) { return out.len(); }
    out.push(item);
    return countDown(item, n - 1, out);
}

func orElse<T>(T? value, T fallback) -> T {
    if (value == null) { return fallback; }
    return value;
}

func same<T>(T a, T b) -> bool { return a == b; }

func nested<T>(T[] xs) -> T[] { return swap(first(xs), last(xs)); }

print(first([1, 2, 3]), " ", first(["a", "b"]));
print(swap(1, 2), " ", swap("x", "y"));
print(first<int>([7]), " ", last([4, 5, 6]), " ", last(["p", "q"]));

Box[] boxes = [Box { value: 10 }, Box { value: 20 }];
print(first(boxes).get(), " ", swap(boxes[0], boxes[1])[0].get(), " ", last(boxes).get());

Pair[] pairs = [Pair { a: 1, b: 2 }, Pair { a: 3, b: 4 }];
Pair p = first(swap(pairs[0], pairs[1]));
print(p.a, " ", p.b, " ", last(pairs).b);

int[] ints = [];
string[] words = [];
print(countDown(5, 3, ints), " ", countDown("w", 2, words), " ", ints, " ", words);
Box[] more = [];
Pair[] spare = [];
print(countDown(boxes[1], 4, more), " ", countDown(Pair { a: 0, b: 9 }, 1, spare));
print(orElse(null, 3), " ", orElse(8, 3), " ", orElse("s", "t"), " ", same("a", "a"), " ", same(1, 2));
print(nested([1, 2, 3]), " ", nested(["u", "v"]));
