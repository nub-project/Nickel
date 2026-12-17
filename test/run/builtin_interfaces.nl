enum Color
{
    Red,
    Green,
    Blue
}

class Money implements Comparable<Money>, Hashable<Money>, Stringable
{
    public int cents;

    public constructor(int cents)
    {
        this.cents = cents;
    }

    public func compareTo(Money other) -> int
    {
        return this.cents - other.cents;
    }

    public func hashCode() -> int
    {
        return this.cents;
    }

    public func equals(Money other) -> bool
    {
        return this.cents == other.cents;
    }

    public func toString() -> string
    {
        return "$" + toString(this.cents);
    }
}

struct Version implements Comparable<Version>, Stringable
{
    public int major;
    public int minor;

    public func compareTo(Version other) -> int
    {
        if (this.major != other.major)
        {
            return this.major - other.major;
        }
        return this.minor - other.minor;
    }

    public func toString() -> string
    {
        return "v" + toString(this.major) + "." + toString(this.minor);
    }
}

func largest<T extends Comparable<T>>(T[] xs) -> T
{
    T best = xs[0];
    for (T x in xs)
    {
        if (x.compareTo(best) > 0)
        {
            best = x;
        }
    }
    return best;
}

func describe<T extends Stringable>(T x) -> string
{
    print(x);
    return "<" + x.toString() + ">";
}

func sameHash<T extends Hashable<T>>(T a, T b) -> bool
{
    return a.equals(b) && a.hashCode() == b.hashCode();
}

print(largest([3, 9, 4]));
print(largest([2.5, 1.5]));
print(largest(["pear", "apple", "zebra", "mango"]));
print(largest([Color.Green, Color.Blue, Color.Red]));
print(largest([new Money(5), new Money(12), new Money(7)]));
print(largest([Version { major: 1, minor: 4 }, Version { major: 2, minor: 0 }, Version { major: 1, minor: 9 }]));
print(describe(42));
print(describe("hi"));
print(describe(Color.Blue));
print(describe(new Money(3)));
print(describe(Version { major: 3, minor: 1 }));
print(sameHash(7, 7), " ", sameHash("a", "b"), " ", sameHash(Color.Red, Color.Red));
print(sameHash(new Money(1), new Money(1)));
