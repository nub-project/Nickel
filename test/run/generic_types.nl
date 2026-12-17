class Box<T>
{
    public T value;
    static int made = 0;

    public constructor(T value)
    {
        this.value = value;
        Box.made = Box.made + 1;
    }

    public func get() -> T
    {
        return this.value;
    }

    public func set(T next) -> void
    {
        this.value = next;
    }

    public func total() -> int
    {
        return Box.made;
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

interface Container<T>
{
    func add(T item) -> void;
    func first() -> T;
    func size() -> int;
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
        return this.items[this.items.len() - 1];
    }

    public func size() -> int
    {
        return this.items.len();
    }
}

class Node<T>
{
    public T value;
    public Node<T>? next;

    public constructor(T value, Node<T>? next)
    {
        this.value = value;
        this.next = next;
    }

    public func length() -> int
    {
        Node<T>? rest = this.next;
        if (rest == null)
        {
            return 1;
        }
        return 1 + rest.length();
    }
}

struct Pair<A, B>
{
    public A first;
    public B second;
}

func sum(Box<int> b, Box<int> c) -> int
{
    return b.get() + c.get();
}

func wrap<T>(T x) -> Box<T>
{
    return new Box<T>(x);
}

Box<int> a = new Box<int>(1);
Box<string> s = new Box<string>("hi");
Box<Box<int>> nested = new Box<Box<int>>(a);
a.set(5);
print(a.get(), " ", s.get(), " ", nested.get().get(), " ", sum(a, wrap(10)));

IntBox ib = new IntBox();
print(ib.twice(), " ", ib.get());

Container<int> c = new Stack<int>();
c.add(1);
c.add(2);
print(c.first(), " ", c.size());
Stack<string> names = new Stack<string>();
names.add("x");
print(names.first());

Node<int> list = new Node<int>(1, new Node<int>(2, new Node<int>(3, null)));
print(list.length(), " ", list.length());

Pair<int, float>[] pairs = [Pair<int, float> { first: 1, second: 1.5 }];
pairs.push(Pair<int, float> { first: 2, second: 2.5 });
Pair<int, float> p = pairs[1];
p.first = 9;
print(pairs[1].first, " ", p.first, " ", pairs.len(), " ", pairs[0].second);
print(pairs[0] == Pair<int, float> { first: 1, second: 1.5 }, " ", pairs[0] == p);
print(a.total(), " ", s.total(), " ", nested.total());
