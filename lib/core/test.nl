class AssertionError implements Stringable
{
    public string message;

    public constructor(string message)
    {
        this.message = message;
    }

    public func toString() -> string
    {
        return this.message;
    }
}

export func assert(bool condition)
{
    if (!condition) { throw new AssertionError("assertion failed"); }
}

export func assertEqual<T>(T expected, T actual)
{
    if (expected != actual) { throw new AssertionError("expected the values to be equal, but they differ"); }
}

// Sema calls this instead of assertEqual when T satisfies Stringable.
func assertEqualShown<T extends Stringable>(T expected, T actual)
{
    if (expected != actual) { throw new AssertionError(`expected ${expected} but got ${actual}`); }
}

export func assertNotEqual<T>(T a, T b)
{
    if (a == b) { throw new AssertionError("expected the values to differ, but they are equal"); }
}

export func fail(string message)
{
    throw new AssertionError(message);
}
