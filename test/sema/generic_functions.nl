func first<T>(T[] xs) -> T
{
    return xs[0];
}

func swap<T>(T a, T b) -> T[]
{
    T[] out = [];
    out.push(b);
    out.push(a);
    return out;
}

func same<T>(T a, T b) -> bool
{
    return a == b && !(a != b);
}

func orNull<T>(T? value, T fallback) -> T
{
    if (value == null)
    {
        return fallback;
    }
    return value;
}

func empty<T>() -> T[]
{
    T[] none = [];
    return none;
}

func pair<A, B>(A a, B b) -> A
{
    B copy = b;
    return a;
}

func count<T>(T[] xs) -> int
{
    return xs.len();
}

func chain<T>(T[] xs) -> T
{
    return first(xs);
}

func wrap<T>(T x) -> T[]
{
    return swap(x, x);
}

func loop<T>(T x, int n) -> T
{
    if (n == 0)
    {
        return x;
    }
    return loop(x, n - 1);
}

int[] numbers = [1, 2, 3];
string[] words = [];
int r1 = first(numbers);
string r2 = first(words);
bool r3 = same(1, 2);
bool r4 = same("a", "b");
int[] r5 = empty<int>();
int r6 = pair(1, "x");
string r7 = pair<string, int>("x", 1);
int r8 = count(words);
int r9 = orNull(null, 5);
int r10 = chain(numbers);
int[] r11 = wrap(4);
int r12 = loop(3, 2);
float r13 = first([1.5, 2.5]);

func addOne<T>(T x) -> T
{
    return x + 1;
}

func order<T>(T a, T b) -> bool
{
    return a < b;
}

func show<T>(T x) -> string
{
    print(x);
    return "${x}";
}

func member<T>(T x) -> int
{
    return x.size;
}

func method<T>(T x) -> int
{
    return x.compareTo(x);
}

func nothing<T>() -> T
{
    T x;
    return null;
}

func mixed<T, U>(T a, U b) -> bool
{
    return a == b;
}

func wrongReturn<T>(T x) -> int
{
    return x;
}

func condition<T>(T x) -> int
{
    if (x)
    {
        return 1;
    }
    return 0;
}

func dup<T>(T a, T b) -> T
{
    return a;
}

func make<T>() -> T[]
{
    T[] none = [];
    return none;
}

func listOf<T>(T[] xs) -> T
{
    return xs[0];
}

int n1 = dup(1, "x");
int n2 = dup(1, 2, 3);
int[] n3 = make();
int[] n4 = make<int, string>();
int[] n5 = make<Missing>();
int n6 = dup<int>(1, "x");
int n7 = dup<string>(1, 2);
int n8 = listOf(5);
int n9 = count<string>(numbers);
