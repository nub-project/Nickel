class Person
{
    public string name;
    public int age;

    public constructor(string name, int age)
    {
        this.name = name;
        this.age = age;
    }
}

struct Item { public string label; public int price; }

func twice(int x) -> int { return x * 2; }

func show(int[] xs)
{
    print(xs.reduce("", (string text, x) => `${text}${x};`));
}

int[] numbers = [3, 1, 4, 1, 5, 9, 2, 6];
show(numbers.map((x) => x * x));
show(numbers.map(twice));
show(numbers.filter((x) => x % 2 == 0));
show(numbers);
for (string s in numbers.map((x) => `<${x}>`)) { print(s); }
print(numbers.reduce(0, (sum, x) => sum + x));
print(numbers.reduce(0.5, (sum, x) => sum + x));

int[] empty;
print(empty.map(twice).len(), " ", empty.filter((x) => true).len(), " ", empty.reduce(7, (a, x) => a + x));
empty.sortBy((a, b) => a - b);
empty.forEach((x) => print(x));

int[3] fixed = [2, 3, 1];
fixed.sortBy((a, b) => b - a);
print(fixed[0], fixed[1], fixed[2]);
show(fixed.map(twice));

Person[] people = [
    new Person("Ann", 41),
    new Person("Bob", 25),
    new Person("Cid", 41),
    new Person("Dee", 25),
    new Person("Eve", 17)
];
people.sortBy((a, b) => a.age.compareTo(b.age));
people.forEach((p) => print(p.name, " ", p.age));

Item[] items = [
    Item { label: "pen", price: 3 },
    Item { label: "desk", price: 120 },
    Item { label: "lamp", price: 35 },
    Item { label: "chair", price: 60 }
];
Item[] dear = items.filter((i) => i.price > 10);
dear.sortBy((a, b) => a.price - b.price);
dear.map((i) => `${i.label}=${i.price}`).forEach((line) => print(line));
print(items.filter((i) => i.price > 10).map((i) => i.price).reduce(0, (sum, price) => sum + price));
print(items[0].label);

func makeNumbering() -> func(string) -> string
{
    int count = 0;
    return (string s) => {
        count++;
        gc();
        return `${count}. ${s}`;
    };
}

var numbering = makeNumbering();
["a", "b"].map(numbering).forEach((s) => print(s));
["c"].map(numbering).forEach((s) => print(s));

int total = 0;
numbers.forEach((x) => total += x);
print(total);
int calls = 0;
numbers.sortBy((a, b) => {
    calls++;
    return a - b;
});
show(numbers);
print(calls > 0);

try
{
    numbers.map((x) => {
        if (x > 3) { throw `too big: ${x}`; }
        return `${x}`;
    });
}
catch (string error)
{
    print(error);
}

try
{
    people.sortBy((a, b) => {
        throw `cannot compare ${a.name} and ${b.name}`;
    });
}
catch (string error)
{
    print(error);
}
