class Box<T>
{
    public static int made = 0;
    public T value;

    public static func make() -> int
    {
        return Box.made;
    }
}

print(Box.made);
print(Box.make());
