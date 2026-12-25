func run(int rounds) -> int
{
    int seed = 1;
    int check = 0;
    for (int round = 0; round < rounds; round++)
    {
        int[] xs = [];
        for (int i = 0; i < 1000000; i++)
        {
            seed = (seed * 1103515245 + 12345) % 2147483648;
            xs.push(seed);
        }
        xs.sort();
        for (int i = 1; i < xs.len(); i++)
        {
            if (xs[i - 1] > xs[i]) { throw "not sorted"; }
        }
        check += xs[0] + xs[500000] + xs[999999];
    }
    return check;
}

print(run(4));
