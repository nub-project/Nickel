// The logistic map and a running sum: each step depends on the previous one.
func run(int steps) -> float
{
    float x = 0.5;
    float sum = 0.0;
    for (int i = 0; i < steps; i++)
    {
        x = 3.7 * x * (1.0 - x);
        sum += x / (1.0 + x * x);
    }
    return sum;
}

print(run(500000000));
