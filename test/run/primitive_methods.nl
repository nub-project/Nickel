enum Color { Red, Green, Blue }

class Holder {
    public float f;
    public string name;
    public Color c;
}

func half() -> float { return 0.5; }

int x = 5;
print(x.compareTo(7), " ", x.compareTo(5), " ", x.compareTo(-1), " ", x.equals(5), " ", x.equals(6));
print((3).compareTo(2), " ", (3).hashCode(), " ", (42).toString(), " ", (-7).toString() == toString(-7));
float nan = 0.0 / 0.0;
print((1.5).compareTo(2.5), " ", nan.compareTo(1.0), " ", (1.0).compareTo(nan), " ", nan.compareTo(nan), " ", nan.equals(nan));
print((0.0).equals(-0.0), " ", (0.0).hashCode() == (-0.0).hashCode(), " ", (1.5).hashCode() == (1.5).hashCode(), " ", (1.5).hashCode() == (2.5).hashCode());
print((1.5).toString(), " ", half().toString(), " ", half().compareTo(1), " ", half().toString() == toString(half()));
print(true.compareTo(false), " ", false.compareTo(true), " ", true.equals(true), " ", true.hashCode(), " ", false.hashCode(), " ", true.toString());
char c = 'я';
print(c.compareTo('a'), " ", c.equals('я'), " ", c.hashCode(), " ", c.toString(), " ", 'a'.compareTo('b'));
string s = "hello";
print(s.compareTo("help"), " ", s.compareTo("hello"), " ", "b".compareTo("a"), " ", "я".compareTo("z"), " ", s.equals("hello"), " ", s.equals("Hello"));
print("".hashCode() == 0xcbf29ce484222325, " ", "a".hashCode() == 0xaf63dc4c8601ec8c, " ", s.hashCode() == ("hel" + "lo").hashCode(), " ", s.toString());
Color k = Color.Blue;
print(k.compareTo(Color.Red), " ", Color.Red.compareTo(k), " ", k.equals(Color.Blue), " ", k.hashCode(), " ", k.toString(), " ", Color.Green.toString() == toString(Color.Green));
Holder h = Holder { f: 2.5, name: "abc", c: Color.Green };
print(h.f.compareTo(2.5), " ", h.name.hashCode() == "abc".hashCode(), " ", h.c.toString(), " ", h.c.compareTo(Color.Blue));
string[] names = ["x", "y"];
print(names[1].compareTo(names[0]), " ", names[0].toString());
