func first<T>(T[] xs) -> T { return xs[0]; }
export func swap<T, U>(T a, U b) -> int { return 0; }
func empty<T>() -> T[] { return []; }
func main2() {
    var a = empty<string>();
    var b = first<int[]>(xs);
    var c = swap<int, Point?>(1, p);
    var d = x < y;
    var e = x < y > z;
    var f = x < 1 > (z);
    var g = x < y + 1 > (z);
    var h = f(a < b, c > d);
}
