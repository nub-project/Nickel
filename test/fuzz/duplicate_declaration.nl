class A {
    public func f(Missing m) -> int { return 1; }
    public func f(Missing m) -> int { return m.side; }
}
func g() {}
func g(Missing m) { print(m.side); }
