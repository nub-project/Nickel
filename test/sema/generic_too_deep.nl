func grow<T>(T x, int n) -> int {
    if (n == 0) { return 0; }
    T[] wrapped = [x];
    return grow<T[]>(wrapped, n - 1);
}

print(grow(1, 40));
