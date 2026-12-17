export class Cell<T> {
    public T value;
    static int made = 0;

    public constructor(T value) {
        this.value = value;
        Cell.made = Cell.made + 1;
    }

    public func get() -> T { return this.value; }
    public func total() -> int { return Cell.made; }
}

export struct Pair<A, B> {
    public A first;
    public B second;
}

export interface Container<T> {
    func add(T item) -> void;
    func size() -> int;
}

export class Stack<T> implements Container<T> {
    private T[] items;

    public constructor() { this.items = []; }
    public func add(T item) -> void { this.items.push(item); }
    public func size() -> int { return this.items.len(); }
    public func top() -> T { return this.items[this.items.len() - 1]; }
}

export func fill(Container<int> c, int n) -> void {
    for (int i = 0; i < n; i += 1) { c.add(i); }
}
