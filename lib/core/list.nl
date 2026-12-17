func indexOf<T>(T[] xs, T x) -> int
{
    for (int i = 0; i < xs.len(); i++)
    {
        if (xs[i] == x) { return i; }
    }
    return -1;
}

func contains<T>(T[] xs, T x) -> bool
{
    return indexOf(xs, x) >= 0;
}
