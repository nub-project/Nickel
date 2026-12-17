class Box<T>
{
    public T value;

    public constructor(T value)
    {
        this.value = value;
    }

    public func get() -> T
    {
        return this.value;
    }

    public func set(T next) -> void
    {
        this.value = next;
    }
}

struct Pair<A, B>
{
    public A first;
    public B second;
}

interface Container<T>
{
    func add(T item) -> void;
    func first() -> T;
}

class Stack<T> implements Container<T>
{
    private T[] items;

    public constructor()
    {
        this.items = [];
    }

    public func add(T item) -> void
    {
        this.items.push(item);
    }

    public func first() -> T
    {
        return this.items[0];
    }
}

class IntBox extends Box<int>
{
    public constructor()
    {
        super(7);
    }

    public func twice() -> int
    {
        return this.get() * 2;
    }
}

class Wrapper<T> extends Box<T>
{
    public constructor(T value)
    {
        super(value);
    }
}

class Node<T>
{
    public T value;
    public Node<T>? next;

    public constructor(T value)
    {
        this.value = value;
        this.next = null;
    }

    public func append(T more) -> void
    {
        this.next = new Node<T>(more);
    }
}

func useAll() -> void
{
    Box<int> a = new Box<int>(1);
    int x = a.get() + 1;
    a.set(x);
    Box<Box<string>> nested = new Box<Box<string>>(new Box<string>("deep"));
    string s = nested.get().get();
    Pair<int, string> p = Pair<int, string> { first: 1, second: "two" };
    int f = p.first;
    Pair<int, string>[] pairs = [p];
    Container<int> c = new Stack<int>();
    c.add(3);
    int head = c.first();
    Box<int> viaSub = new IntBox();
    IntBox ib = new IntBox();
    int t = ib.twice() + ib.value;
    Box<float> w = new Wrapper<float>(1.5);
    Node<string> list = new Node<string>("a");
    list.append("b");
    string second = list.next?.value ?? "none";
    Box<int>? maybe = null;
    Box<int>[] boxes = [a, viaSub];
}

func wrongCount() -> void
{
    Box<int, int> a = new Box<int, int>(1);
    Pair<int> p = Pair<int> { first: 1, second: 2 };
}

func noInference() -> void
{
    Box<int> a = new Box(1);
    Box b = a;
}

func notGeneric() -> void
{
    IntBox<int> a = new IntBox<int>();
}

func different() -> void
{
    Box<string> s = new Box<int>(1);
    Box<int> i = new Box<string>("a");
    Container<string> c = new Stack<int>();
    Box<string> sub = new IntBox();
}

func wrongMembers() -> void
{
    Box<int> a = new Box<int>(1);
    string bad = a.get();
    a.set("text");
    Box<int> c = new Box<int>("text");
    Pair<int, string> p = Pair<int, string> { first: "x", second: "y" };
    Node<int> n = new Node<int>(1);
    string tail = n.next?.value ?? "none";
}

class StringStack implements Container<string>
{
    public func add(int item) -> void
    {
    }

    public func first() -> string
    {
        return "";
    }
}

class ListLike implements Container
{
    public func add(int item) -> void
    {
    }

    public func first() -> int
    {
        return 0;
    }
}

class Bad extends Box<int, int>
{
}

class Opaque<T>
{
    public T value;

    public constructor(T value)
    {
        this.value = value;
    }

    public func sum() -> int
    {
        return this.value + 1;
    }

    public func nothing() -> T
    {
        T empty;
        return empty;
    }
}
