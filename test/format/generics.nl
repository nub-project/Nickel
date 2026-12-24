class Box < T extends Comparable < T >> { public T value; }
func first < T > (T [ ] xs) -> T { return xs [0]; }
func main() {
    Box < Box < int >> b = new Box < Box < int > > (new Box<int>(1));
    Map < string, int > ? m = null;
    var f = first < int > ([1]);
    func (Box < int >) -> int g = null;
    (func () -> void) ? h = null;
    bool x = a < b && c > d;
    bool y = a < b >> 1;
    bool z = a < b >= c;
    for (int i = 0; i < n; i++) { }
    List < int > [ ] ls;
    var e = empty < string > ();
    var q = Box < int > { value: 1 };
}
func g(Map<K, V> m, Box<int> b) {
    f(a < b, c > d);
    var v = [x, a < b, c > d];
    f<int>(a < b, c > ~d);
    var h = (Box<int> first, Box<int> second) => first;
    for (Box<int> item in items) {}
}
