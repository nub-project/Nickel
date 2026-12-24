class Card implements Comparable<Card>
{
    public int rank;
    public string suit;

    public constructor(int rank, string suit)
    {
        this.rank = rank;
        this.suit = suit;
    }

    public func compareTo(Card other) -> int
    {
        return this.rank - other.rank;
    }
}

struct Entry implements Comparable<Entry>
{
    public int key;
    public string tag;

    public func compareTo(Entry other) -> int
    {
        return this.key - other.key;
    }
}

func sortedCopy<T extends Comparable<T>>(T[] xs) -> T[]
{
    T[] copy;
    for (T x in xs) { copy.push(x); }
    copy.sort();
    return copy;
}

int[] numbers = [5, -2, 9, 1, 5, 0, -7];
int[] alias = numbers;
numbers.sort();
for (int x in alias) { print(x); }

int[4] fixed = [4, 3, 2, 1];
fixed.sort();
print(fixed[0], " ", fixed[1], " ", fixed[2], " ", fixed[3]);

string[] words = ["pear", "apple", "яблуко", "Zebra", "app", ""];
words.sort();
for (string w in words) { print("'", w, "'"); }

int[] sorted = [1, 2, 3, 4, 5];
sorted.sort();
print(sorted[0], " ", sorted[4], " ", sorted.len());

int[] empty;
empty.sort();
print(empty.len());

int[] single = [8];
single.sort();
print(single[0]);

Entry[] entries = [
    Entry { key: 2, tag: "a" },
    Entry { key: 1, tag: "b" },
    Entry { key: 2, tag: "c" },
    Entry { key: 1, tag: "d" },
    Entry { key: 2, tag: "e" }
];
entries.sort();
for (Entry e in entries) { print(e.key, " ", e.tag); }

Card[] cards = [new Card(12, "hearts"), new Card(3, "clubs"), new Card(12, "spades"), new Card(7, "clubs")];
for (Card c in sortedCopy(cards)) { print(c.rank, " ", c.suit); }
print(cards[0].rank);

int[] many;
int seed = 1;
int before = 0;
for (int i = 0; i < 10000; i++)
{
    seed = (seed * 1103 + 12345) % 65536;
    many.push(seed);
    before += seed;
}
many.sort();
int after = many[0];
bool ordered = true;
for (int i = 1; i < many.len(); i++)
{
    after += many[i];
    if (many[i - 1] > many[i]) { ordered = false; }
}
print(many.len(), " ", ordered, " ", before == after);
