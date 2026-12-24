enum Color
{
    Red,
    Green
}

class Money implements Stringable
{
    public int cents;

    public constructor(int cents)
    {
        this.cents = cents;
    }

    public func toString() -> string
    {
        return "$" + toString(this.cents);
    }
}

struct Point implements Stringable
{
    public int x;

    public func toString() -> string
    {
        return "p" + toString(this.x);
    }
}

struct Size
{
    public int width;
}

class Box
{
    public constructor() {}

    public func toString() -> string
    {
        return "box";
    }
}

func run(func() body)
{
    try
    {
        body();
        print("pass");
    }
    catch (AssertionError e)
    {
        print(e);
    }
}

func checkBoth<T extends Stringable>(T a, T b)
{
    assertEqual(a, b);
}

func checkHidden<T>(T a, T b)
{
    assertEqual(a, b);
}

run(() => { assert(1 < 2); });
run(() => { assert(1 > 2); });

run(() => { assertEqual(3, 3); });
run(() => { assertEqual(3, 4); });
run(() => { assertEqual<float>(1.5, 2); });
run(() => { assertEqual("a" + "b", "ab"); });
run(() => { assertEqual("a", "b"); });
run(() => { assertEqual(true, false); });
run(() => { assertEqual('x', 'y'); });
run(() => { assertEqual(Color.Red, Color.Red); });
run(() => { assertEqual(Color.Red, Color.Green); });

Money money = new Money(5);
run(() => { assertEqual(money, money); });
run(() => { assertEqual(money, new Money(7)); });
run(() => { assertEqual(Point { x: 1 }, Point { x: 1 }); });
run(() => { assertEqual(Point { x: 1 }, Point { x: 2 }); });
run(() => { assertEqual(Size { width: 1 }, Size { width: 2 }); });
run(() => { assertEqual(new Box(), new Box()); });
run(() => { assertEqual([1], [1]); });
int? missing = null;
run(() => { assertEqual(missing, null); });
run(() => { assertEqual<int?>(missing, 1); });
run(() => { checkBoth(1, 2); });
run(() => { checkHidden(1, 2); });

run(() => { assertNotEqual(1, 2); });
run(() => { assertNotEqual(1, 1); });
run(() => { assertNotEqual("a", "a"); });
run(() => { assertNotEqual(new Box(), new Box()); });

run(() => { fail("boom " + toString(1)); });

func(bool) check = assert;
run(() => { check(false); });

try { fail("kept"); }
catch (AssertionError e) { print(e.message); }
