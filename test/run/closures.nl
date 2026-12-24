class Counter {
    public int count;
    public func(int) -> int adder;
    public constructor() {
        this.adder = (int n) => n + this.count;
    }
    public func incrementer() -> func() -> int {
        return () => {
            this.count++;
            return this.count;
        };
    }
}
struct Point { public int x; public int y; }
class Base {
    public func name() -> string { return "base"; }
}
class Derived extends Base {
    public override func name() -> string { return "derived"; }
    public func parentName() -> func() -> string { return () => super.name() + "/" + this.name(); }
}
class Box<T> {
    public T value;
    public func getter() -> func() -> T { return () => this.value; }
}

func makeCounter() -> func() -> int {
    int count = 0;
    return () => {
        count++;
        return count;
    };
}

func adder(int start, string label, float step) -> func() -> string {
    return () => {
        start += 1;
        label += "!";
        step = step * 2.0;
        return `${label} ${start} ${step}`;
    };
}

func shared() {
    int value = 1;
    var add = (int n) => { value += n; };
    var read = () => value;
    add(5);
    print(read(), " ", value);
    value = 100;
    add(1);
    print(read());
}

func loops() {
    (func() -> int)[] made = [];
    for (var x in [10, 20, 30]) {
        made.push(() => x);
        x++;
    }
    for (int i = 0; i < 3; i++) {
        made.push(() => i);
    }
    int w = 0;
    while (w < 2) {
        int copy = w * 7;
        made.push(() => copy);
        w++;
    }
    for (var f in made) {
        print(f());
    }
}

func nested() -> func() -> func() -> int {
    int a = 1;
    Point p = Point { x: 2, y: 3 };
    return () => {
        int b = 10;
        return () => {
            a++;
            b++;
            p.x++;
            return a * 1000 + b * 10 + p.x;
        };
    };
}

func unwinding() {
    string log = "";
    try {
        var boom = (int n) => {
            try {
                if (n > 0) { throw `boom ${n}`; }
                return "quiet";
            } finally {
                log += "inner;";
            }
        };
        print(boom(0));
        print(boom(2));
    } catch (string error) {
        var show = () => error;
        print("caught ", show());
    } finally {
        var end = () => { log += "outer"; };
        end();
    }
    print(log);
}

func maybe(int? start) {
    int? held = start;
    var reset = () => { held = null; };
    var read = () => held ?? -1;
    print(read());
    reset();
    print(read(), " ", held);
}

func remember<T>(T value) -> func() -> T {
    return () => value;
}

var makeOne = makeCounter();
var makeTwo = makeCounter();
print(makeOne(), makeOne(), makeOne(), " ", makeTwo());

var talk = adder(5, "go", 0.5);
gc();
talk();
print(talk());

shared();
loops();

var outer = nested()();
gc();
print(outer());
print(outer());

(func() -> int)[] topLevel = [];
for (var name in ["a", "bb", "ccc"]) {
    topLevel.push(() => name.len());
}
for (int j = 0; j < 2; j++) {
    topLevel.push(() => j);
}
for (var f in topLevel) {
    print(f());
}

int total = 5;
var bump = () => { total++; };
bump();
print(total);

{
    Point point = Point { x: 1, y: 2 };
    var move = () => { point.x += 10; };
    move();
    point.y = 20;
    var show = () => `${point.x},${point.y}`;
    print(show());

    func(int) -> int factorial = (int n) => n;
    factorial = (int n) => {
        if (n <= 1) { return 1; }
        return n * factorial(n - 1);
    };
    print(factorial(5));
}

Counter counter = new Counter();
var next = counter.incrementer();
next();
next();
(func(int) -> int)[] stored = [counter.adder];
Counter holder = new Counter();
{
    int offset = 40;
    holder.adder = (int n) => n + offset;
}
gc();
print(next(), " ", counter.count, " ", stored[0](1), " ", holder.adder(2));

Derived derived = Derived { };
print(derived.parentName()());

Box<string> box = Box<string> { value: "" };
box.value = "boxed";
var get = box.getter();
box.value = "changed";
print(get());

var text = remember("kept");
var point = remember(Point { x: 4, y: 5 });
var half = remember(0.5);
gc();
print(text(), " ", point().y, " ", half());

unwinding();
maybe(3);

func leave(bool early) -> int {
    int runs = 0;
    for (int i = 0; i < 2; i++) {
        try {
            if (early) { return 7; }
        } finally {
            var count = () => { runs++; };
            count();
        }
    }
    return runs;
}
print(leave(false), " ", leave(true));

var scaled = (int n) => () => n * 10;
var four = scaled(4);
gc();
print(four());

class Tally { public int hits; }

func watch() -> func() -> string {
    Tally tally = Tally { hits: 1 };
    Tally first = tally;
    var change = () => {
        tally.hits += 5;
        tally = Tally { hits: 100 };
    };
    var read = () => `${tally.hits} ${first.hits}`;
    change();
    return read;
}

var watched = watch();
gc();
print(watched());
