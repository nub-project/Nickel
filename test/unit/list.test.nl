struct Card implements Comparable<Card> {
    public int rank;
    public string name;

    public func compareTo(Card other) -> int {
        return this.rank.compareTo(other.rank);
    }
}

func ints(int[] xs) -> string {
    return join(xs.map((x) => toString(x)), " ");
}

func isEven(int x) -> bool {
    return x % 2 == 0;
}

test "contains and indexOf on a list" {
    int[] xs = [5, 7, 5, 9];
    assert(xs.contains(9));
    assert(!xs.contains(4));
    assertEqual(0, xs.indexOf(5));
    assertEqual(3, xs.indexOf(9));
    assertEqual(-1, xs.indexOf(4));
}

test "contains and indexOf on an array, strings and an empty list" {
    string[3] words = ["так", "ні", ""];
    assert(words.contains("ні"));
    assertEqual(2, words.indexOf(""));
    int[] empty = [];
    assert(!empty.contains(0));
    assertEqual(-1, empty.indexOf(0));
}

test "sort orders lists and arrays of every length" {
    int[] xs = [5, -1, 3, 3, 0, 12, -7];
    xs.sort();
    assertEqual("-7 -1 0 3 3 5 12", ints(xs));
    int[] one = [1];
    one.sort();
    assertEqual("1", ints(one));
    int[] empty = [];
    empty.sort();
    assertEqual(0, empty.len());
    int[4] fixedArray = [4, 3, 2, 1];
    fixedArray.sort();
    assertEqual("1 2 3 4", join(fixedArray.map((x) => toString(x)), " "));
    string[] words = ["б", "a", "ab", "", "а"];
    words.sort();
    assertEqual("|a|ab|а|б", join(words, "|"));
}

test "sort is stable" {
    Card[] cards = [Card { rank: 2, name: "a" }, Card { rank: 1, name: "b" }, Card { rank: 2, name: "c" },
        Card { rank: 1, name: "d" }, Card { rank: 2, name: "e" }];
    cards.sort();
    assertEqual("bdace", join(cards.map((c) => c.name), ""));
}

test "sort puts NaN last" {
    float zero = 0.0;
    float[] xs = [2.0, zero / zero, -1.0, 1.0];
    xs.sort();
    assertEqual(-1.0, xs[0]);
    assertEqual(2.0, xs[2]);
    assert(xs[3] != xs[3]);
}

test "sortBy uses the given order" {
    int[] xs = [2, 9, 4, 1, 6];
    xs.sortBy((a, b) => b.compareTo(a));
    assertEqual("9 6 4 2 1", ints(xs));
    xs.sortBy((a, b) => (a % 2).compareTo(b % 2));
    assertEqual("6 4 2 9 1", ints(xs));
}

test "map changes the element type and keeps the source" {
    int[] xs = [1, 2, 3];
    string[] texts = xs.map((x) => repeat("*", x));
    assertEqual("*,**,***", join(texts, ","));
    assertEqual("1 2 3", ints(xs));
    int[] empty = [];
    assertEqual(0, empty.map((x) => x + 1).len());
}

test "filter keeps the order and takes a named function" {
    int[] xs = [1, 2, 3, 4, 5, 6];
    assertEqual("2 4 6", ints(xs.filter(isEven)));
    assertEqual(0, xs.filter((x) => x > 10).len());
}

test "reduce folds from the left" {
    int[] xs = [1, 2, 3];
    assertEqual("0123", xs.reduce("0", (text, x) => text + toString(x)));
    int[] empty = [];
    assertEqual(42, empty.reduce(42, (sum, x) => sum + x));
}

test "forEach visits every element in order" {
    int[] xs = [3, 1, 2];
    int[] seen = [];
    xs.forEach((x) => {
        seen.push(x);
    });
    assertEqual("3 1 2", ints(seen));
}
