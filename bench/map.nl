func run(int count) -> int
{
    var map = new Map<int, int>();
    for (int i = 0; i < count; i++)
    {
        map.put(i * 7, i);
    }
    int sum = 0;
    for (int i = 0; i < count * 14; i++)
    {
        sum += map.get(i) ?? 0;
    }
    return sum;
}

print(run(1000000));
