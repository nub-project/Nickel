func apply(func(int) -> int f, int value) -> int
{
    return f(value);
}

func run(int count) -> int
{
    int sum = 0;
    for (int i = 0; i < count; i++)
    {
        sum += apply((x) => x + i, 1);
    }
    return sum;
}

print(run(10000000));
