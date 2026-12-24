export class Shape<T> extends Base<T> implements Named {
    private static int count = 0;
    public constructor(string name) { super(name); }
    public override func area() -> float { return 0.0; }
    func copy() -> Point { return Point { x: 1 }; }
}
interface Named { func name() -> string; }
func main() {
    if (a) {
    } else { b(); }
    try { run(); } catch (Error e) { } finally { }
    xs.sort((a, b) => { return a - b; });
}
