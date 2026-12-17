class Plain
{
    public constructor() { }
}

func show<T>(T x) -> string
{
    print(x);
    return "";
}

func largest<T extends Comparable<T>>(T[] xs) -> T
{
    return xs[0];
}

func label<T extends Stringable>(T x) -> string
{
    return x.toString();
}

largest([1, 2]);
largest([true]);
largest([new Plain()]);
label(1.5);
label(new Plain());
Hashable<int> h = 3;
