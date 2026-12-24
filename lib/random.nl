import { nowMillis, monotonicNanos } from "std/time";

// splitmix64's output function; the caller advances its state by the golden gamma.
func mix(int state) -> int
{
    int z = state;
    z = (z ^ z.shiftRightUnsigned(30)).wrappingMul(0xBF58476D1CE4E5B9);
    z = (z ^ z.shiftRightUnsigned(27)).wrappingMul(0x94D049BB133111EB);
    return z ^ z.shiftRightUnsigned(31);
}

export class Random
{
    int s0;
    int s1;
    int s2;
    int s3;

    public constructor(int seed)
    {
        const int gamma = 0x9E3779B97F4A7C15;
        int state = seed.wrappingAdd(gamma);
        this.s0 = mix(state);
        state = state.wrappingAdd(gamma);
        this.s1 = mix(state);
        state = state.wrappingAdd(gamma);
        this.s2 = mix(state);
        state = state.wrappingAdd(gamma);
        this.s3 = mix(state);
    }

    public static func create() -> Random
    {
        return new Random(nowMillis() ^ monotonicNanos());
    }

    // One step of xoshiro256**.
    func next() -> int
    {
        int result = this.s1.wrappingMul(5).rotateLeft(7).wrappingMul(9);
        int t = this.s1 << 17;
        this.s2 ^= this.s0;
        this.s3 ^= this.s1;
        this.s1 ^= this.s2;
        this.s0 ^= this.s3;
        this.s2 ^= t;
        this.s3 = this.s3.rotateLeft(45);
        return result;
    }

    public func nextInt(int max) -> int
    {
        if (max <= 0) { throw "nextInt needs a positive max"; }
        const int largest = 0x7FFFFFFFFFFFFFFF;
        // Draws above the last whole multiple of max would favour small results.
        int limit = largest - (largest % max + 1) % max;
        int x = this.next().shiftRightUnsigned(1);
        while (x > limit) { x = this.next().shiftRightUnsigned(1); }
        return x % max;
    }

    public func nextRange(int low, int high) -> int
    {
        if (low > high) { throw "nextRange needs low <= high"; }
        int count = high.wrappingSub(low).wrappingAdd(1);
        if (count > 0) { return low + this.nextInt(count); }
        // At least half of all int values are in the range, or all of them.
        int x = this.next();
        while (x < low || x > high) { x = this.next(); }
        return x;
    }

    public func nextFloat() -> float
    {
        float bits = this.next().shiftRightUnsigned(11);
        return bits / 9007199254740992.0;
    }

    public func nextBool() -> bool
    {
        return this.next() < 0;
    }
}

export func shuffle<T>(Random random, T[] xs)
{
    for (int i = xs.len() - 1; i > 0; i--)
    {
        int j = random.nextInt(i + 1);
        T swapped = xs[i];
        xs[i] = xs[j];
        xs[j] = swapped;
    }
}
