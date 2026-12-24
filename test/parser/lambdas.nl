var double = (x) => x * 2;
var add = (int a, int b) => a + b;
var hello = () => { print("hi"); };
var empty = () => {};
var mixed = (int a, b) => a;
var compound = (Box<int> box, int[] xs, (func(int) -> int)? f, func() g) => box;
var nested = (x) => (y) => x + y;
var called = ((x) => x)(5);

apply(3, (x) => x + 1, () => 0);
f = (x) => total += x;
var chosen = f ?? (x) => x;

var block = (int n) => {
    if (n > 0) {
        each((x) => {
            print(x + n);
        });
    }
    return n;
};

func make() -> func(int) -> int {
    return (x) => x;
}

(a);
(a) + b;
((a));
(a)(b);
(a + b) * (c);
