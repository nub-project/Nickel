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

func sort<T extends Comparable<T>>(T[] xs)
{
    sortBy(xs, (a, b) => a.compareTo(b));
}

func sortBy<T>(T[] xs, func(T, T) -> int compare)
{
    int n = xs.len();
    T[] buffer;
    for (T x in xs) { buffer.push(x); }
    for (int width = 1; width < n; width *= 2)
    {
        for (int low = 0; low + width < n; low += 2 * width)
        {
            int mid = low + width;
            int high = mid + width;
            if (high > n) { high = n; }
            for (int i = low; i < high; i++) { buffer[i] = xs[i]; }
            int left = low;
            int right = mid;
            for (int i = low; i < high; i++)
            {
                if (left == mid || (right < high && compare(buffer[right], buffer[left]) < 0))
                {
                    xs[i] = buffer[right];
                    right++;
                }
                else
                {
                    xs[i] = buffer[left];
                    left++;
                }
            }
        }
    }
}

func map<T, R>(T[] xs, func(T) -> R f) -> R[]
{
    R[] result;
    for (T x in xs) { result.push(f(x)); }
    return result;
}

func filter<T>(T[] xs, func(T) -> bool f) -> T[]
{
    T[] result;
    for (T x in xs)
    {
        if (f(x)) { result.push(x); }
    }
    return result;
}

func reduce<T, A>(T[] xs, A initial, func(A, T) -> A f) -> A
{
    A result = initial;
    for (T x in xs) { result = f(result, x); }
    return result;
}

func forEach<T>(T[] xs, func(T) f)
{
    for (T x in xs) { f(x); }
}
