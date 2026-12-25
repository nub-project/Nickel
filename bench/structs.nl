struct Particle
{
    public float x;
    public float y;
    public float vx;
    public float vy;
}

func run(int count, int steps) -> float
{
    Particle[] particles = [];
    for (int i = 0; i < count; i++)
    {
        particles.push(Particle { x: 0.0, y: 0.0, vx: 0.001 * (i % 100), vy: 1.0 });
    }
    for (int step = 0; step < steps; step++)
    {
        for (int i = 0; i < particles.len(); i++)
        {
            Particle p = particles[i];
            p.vy -= 0.01;
            p.x += p.vx;
            p.y += p.vy;
            particles[i] = p;
        }
    }
    float sum = 0.0;
    for (var p in particles) { sum += p.x + p.y; }
    return sum;
}

print(run(100000, 2500));
