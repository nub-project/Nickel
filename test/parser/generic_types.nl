interface Container<T> { func get() -> T; }
interface Both<A, B> extends Container<A>, Other<B, Pair<A, B>> { }
export class Box<T> implements Container<T> {
    public T value;
    public Box<T>? next;
    public func get() -> T { return value; }
}
struct Pair<A, B> implements Container<A> {
    public A first;
    public B second;
}
class IntBox extends Box<int> implements Container<int> { }
class Deep<T> extends Box<Box<T>> { }
func main2() {
    Box<int> a = new Box<int>(1);
    Box<int>? b = null;
    Box<int>[] c = [];
    Box<int>?[3] d;
    Box<Box<int>> e = new Box<Box<int>>(a);
    Box<Box<Box<int>>>[] f;
    Pair<int, string[]> g = Pair<int, string[]> { first: 1 };
    var h = Box<int> { value: 1 };
    var i = Box<Pair<int, int>> { };
    var j = new Pair<Box<int>, string>(a, "s");
    var k = x < y;
    var l = x < y >> 1;
    var m = x < y >= z;
    x >>= y;
    var o = a < b > c;
    var p = x < Box { };
    for (Box<int> q in c) { }
    try { } catch (Box<string> r) { }
}
