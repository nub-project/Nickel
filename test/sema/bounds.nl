interface Shape
{
    func area() -> int;
}

interface Named
{
    func name() -> string;
}

class Square implements Shape
{
    public constructor() { }
    public func area() -> int { return 1; }
}

class Lookalike
{
    public constructor() { }
    public func area() -> int { return 2; }
}

class Blob
{
    public constructor() { }
}

class Both implements Shape, Named
{
    public constructor() { }
    public func area() -> int { return 3; }
    public func name() -> string { return "both"; }
}

enum Color { Red }

func biggest<T extends Shape>(T a, T b) -> T
{
    int n = a.area();
    a.volume();
    a.area(1);
    return b;
}

func plain<T>(T a) -> int
{
    return a.area();
}

func twice<T extends Shape>(T a) -> T
{
    return a;
}

class Holder<T extends Shape>
{
    public T item;
    public func size() -> int { return this.item.area() + this.item.nothing(); }
}

struct Slot<T extends Shape>
{
    public T item;
}

class Later
{
    public Holder<Blob> early;
}

class Wrap<U>
{
    public Holder<U> inner;
}

class Fine<U extends Shape>
{
    public Holder<U> inner;
}

class Wide<A extends Named, B extends Shape> { }

class Bad1<T extends int> { }
class Bad2<T extends Square> { }
class Bad3<T extends Missing> { }
class Bad4<T extends Shape?> { }

func calls() -> void
{
    twice(new Square());
    twice(new Lookalike());
    twice(new Blob());
    twice(3);
    twice("s");
    twice([1]);
    twice<Lookalike>(new Lookalike());
    twice(new Both());
}

func uses(Holder<Lookalike> a, Slot<Color> b, Holder<Square?> c, Wide<Both, Blob> d, Wide<Both, Both> e) -> void { }
