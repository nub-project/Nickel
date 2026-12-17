interface Comparable<T>
{
    func compareTo(T other) -> int;
}

interface Hashable<T>
{
    func hashCode() -> int;
    func equals(T other) -> bool;
}

interface Stringable
{
    func toString() -> string;
}
