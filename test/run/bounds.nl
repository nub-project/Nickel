interface Shape
{
    func area() -> int;
}

interface Ordered<T>
{
    func compareTo(T other) -> int;
}

class Square implements Shape, Ordered<Square>
{
    public int side;

    public constructor(int side)
    {
        this.side = side;
    }

    public func area() -> int
    {
        return this.side * this.side;
    }

    public func compareTo(Square other) -> int
    {
        return this.side - other.side;
    }
}

struct Rect implements Shape
{
    public int w;
    public int h;

    public func area() -> int
    {
        return this.w * this.h;
    }
}

func biggest<T extends Shape>(T a, T b) -> T
{
    if (a.area() >= b.area())
    {
        return a;
    }
    return b;
}

func larger<T extends Ordered<T>>(T[] items) -> T
{
    T best = items[0];
    for (T item in items)
    {
        if (item.compareTo(best) > 0)
        {
            best = item;
        }
    }
    return best;
}

func total<S extends Shape, L extends Ordered<S>>(S one, L other) -> int
{
    return one.area();
}

class Holder<T extends Shape>
{
    public T item;

    public constructor(T item)
    {
        this.item = item;
    }

    public func doubled() -> int
    {
        return this.item.area() * 2;
    }
}

struct Slot<T extends Shape>
{
    public T item;
}

interface Source<T extends Shape>
{
    func take() -> T;
}

class Maker implements Source<Square>
{
    public constructor() { }

    public func take() -> Square
    {
        return new Square(6);
    }
}

func areaOf<T extends Shape>(Source<T> source) -> int
{
    return source.take().area();
}

func viaHolder<T extends Shape>(T x) -> int
{
    Holder<T> h = new Holder<T>(x);
    return h.doubled();
}

Square s3 = new Square(3);
Square s5 = new Square(5);
print(biggest(s3, s5).side, " ", biggest<Square>(s5, s3).area());
Rect r1 = Rect { w: 2, h: 8 };
Rect r2 = Rect { w: 3, h: 3 };
print(biggest(r1, r2).area());
print(larger([s3, s5, new Square(4)]).side);
print(new Holder<Square>(s3).doubled(), " ", new Holder<Rect>(r1).doubled());
Slot<Square> slot = Slot<Square> { item: s5 };
print(slot.item.area());
print(areaOf<Square>(new Maker()), " ", viaHolder(r2));
print(total(s3, s5));
