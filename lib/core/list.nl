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
                if (left == mid || (right < high && buffer[right].compareTo(buffer[left]) < 0))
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
