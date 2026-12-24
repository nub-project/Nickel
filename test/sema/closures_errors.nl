struct Meter {
    public int value;
    public constructor(int value) {
        this.value = value;
        var log = () => { print(this.value); };
    }
    public func reader() -> func() -> int {
        return () => this.value;
    }
    public func doubler() -> int { return this.value * 2; }
    public func nested() -> func() -> func() -> int {
        return () => () => this.doubler();
    }
    public func copied() -> func() -> int {
        int value = this.value;
        return () => value;
    }
}
