enum Suit {
    Hearts,
    Spades
}

test "add reports whether the item is new" {
    var s = new Set<string>();
    assert(s.add("a"));
    assert(s.add("б"));
    assert(!s.add("a"));
    assertEqual(2, s.len());
    assert(s.has("б"));
    assert(!s.has("c"));
}

test "remove and the insertion order" {
    var s = new Set<int>();
    for (int i = 1; i <= 4; i++) {
        s.add(i);
    }
    assert(s.remove(2));
    assert(!s.remove(2));
    assert(s.add(2));
    assertEqual("1 3 4 2", join(s.items().map((x) => toString(x)), " "));
}

test "clear" {
    var s = new Set<int>();
    s.add(1);
    s.clear();
    assertEqual(0, s.len());
    assertEqual(0, s.items().len());
    assert(s.add(1));
}

test "enum items and many items" {
    var suits = new Set<Suit>();
    assert(suits.add(Suit.Spades));
    assert(!suits.add(Suit.Spades));
    assert(!suits.has(Suit.Hearts));
    var numbers = new Set<int>();
    for (int i = 0; i < 1000; i++) {
        numbers.add(i % 300);
    }
    assertEqual(300, numbers.len());
}
