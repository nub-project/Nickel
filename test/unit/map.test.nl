enum Color {
    Red,
    Green,
    Blue
}

struct Clash implements Hashable<Clash> {
    public int id;

    public func hashCode() -> int {
        return 7;
    }

    public func equals(Clash other) -> bool {
        return this.id == other.id;
    }
}

func keysOf(Map<int, string> m) -> string {
    return join(m.keys().map((k) => toString(k)), " ");
}

test "put, get, has and len" {
    var m = new Map<string, int>();
    assertEqual(0, m.len());
    assert(m.get("one") == null);
    assert(!m.has("one"));
    m.put("one", 1);
    m.put("два", 2);
    m.put("", 0);
    assertEqual(3, m.len());
    assertEqual(2, m.get("два") ?? -1);
    assertEqual(0, m.get("") ?? -1);
    assert(m.has("one"));
    assert(m.get("three") == null);
}

test "putting a key again replaces the value and keeps the position" {
    var m = new Map<int, string>();
    m.put(1, "a");
    m.put(2, "b");
    m.put(1, "c");
    assertEqual(2, m.len());
    assertEqual("1 2", keysOf(m));
    assertEqual("c b", join(m.values(), " "));
}

test "remove keeps the order and a key added again goes last" {
    var m = new Map<int, string>();
    for (int i = 0; i < 5; i++) {
        m.put(i, toString(i));
    }
    assert(m.remove(1));
    assert(!m.remove(1));
    assert(!m.remove(100));
    assertEqual(4, m.len());
    assertEqual("0 2 3 4", keysOf(m));
    m.put(1, "back");
    assertEqual("0 2 3 4 1", keysOf(m));
    assertEqual("back", m.get(1) ?? "");
}

test "many insertions and removals survive rebuilds" {
    var m = new Map<int, int>();
    for (int i = 0; i < 500; i++) {
        m.put(i, i * 2);
    }
    for (int i = 0; i < 500; i += 2) {
        assert(m.remove(i));
    }
    assertEqual(250, m.len());
    for (int i = 0; i < 500; i++) {
        assertEqual(i % 2 == 1, m.has(i));
    }
    assertEqual(1, m.keys()[0]);
    assertEqual(499, m.keys()[249]);
    assertEqual(998, m.values()[249]);
}

test "clear empties the map and it can be used again" {
    var m = new Map<int, string>();
    m.put(1, "a");
    m.clear();
    assertEqual(0, m.len());
    assert(!m.has(1));
    assertEqual(0, m.keys().len());
    m.put(2, "b");
    assertEqual("2", keysOf(m));
}

test "entries pairs keys with values" {
    var m = new Map<string, int>();
    m.put("x", 1);
    m.put("y", 2);
    string text = "";
    for (var entry in m.entries()) {
        text += `${entry.key}=${entry.value};`;
    }
    assertEqual("x=1;y=2;", text);
}

test "keys with the same hash stay apart" {
    var m = new Map<Clash, int>();
    for (int i = 0; i < 20; i++) {
        m.put(Clash { id: i }, i);
    }
    assert(m.remove(Clash { id: 0 }));
    assert(m.remove(Clash { id: 10 }));
    assert(m.remove(Clash { id: 19 }));
    assertEqual(17, m.len());
    assertEqual(11, m.get(Clash { id: 11 }) ?? -1);
    assert(!m.has(Clash { id: 10 }));
}

test "float, char, bool and enum keys" {
    var floats = new Map<float, int>();
    float zero = 0.0;
    floats.put(0.0, 1);
    floats.put(-zero, 2);
    floats.put(zero / zero, 3);
    floats.put(zero / zero, 4);
    assertEqual(2, floats.len());
    assertEqual(2, floats.get(0.0) ?? -1);
    assertEqual(4, floats.get(zero / zero) ?? -1);
    var chars = new Map<char, bool>();
    chars.put('ї', true);
    assert(chars.has('ї'));
    var flags = new Map<bool, int>();
    flags.put(true, 1);
    flags.put(false, 0);
    assertEqual(2, flags.len());
    var colors = new Map<Color, string>();
    colors.put(Color.Blue, "b");
    assertEqual("b", colors.get(Color.Blue) ?? "");
    assert(!colors.has(Color.Red));
}
