export struct Pair {
    public int a;
    public int b;
}

export func first<T>(T[] xs) -> T { return xs[0]; }

export func swap<T>(T a, T b) -> T[] {
    T[] out = [];
    out.push(b);
    out.push(a);
    return out;
}

export func second<T>(T[] xs) -> T { return first(swap(xs[0], xs[1])); }

export func repeatInto<T>(T item, int n, T[] out) -> int {
    if (n == 0) { return out.len(); }
    out.push(item);
    return repeatInto(item, n - 1, out);
}
