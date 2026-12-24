func(int, string) -> bool match;
func(int) print_one = show;
func(int) -> void explicit;
func() -> func(int) -> int curried;
func() -> int? maybeResult;
(func(int) -> int)? maybeFunc;
(func(int) -> int)[] table;
(func())[3] fixed;
(func() -> int)?[] maybes;
(func())[]? maybeList;
(func(func(int) -> int, (func())?) -> (func() -> int)[])? nested;
const func() constant = show;
Box<func(int) -> int> boxed;
Map<string, (func(int))?[]> mapped = new Map<string, (func(int))?[]>();
Box<Box<func()>> twice;
var made = empty<func(int) -> int>();
var literal = Box<func() -> int> { value: one };
(func())?[][2] deep;

func apply(int x, func(int) -> int f, (func())? done) -> func(int) -> int {
    func(int) -> int local = f;
    (func())[] pending = [done];
    for (func() job in pending) { job(); }
    for (var job in pending) { job(); }
    for (func(int) g = f; x < 1; x++) { g(x); }
    return local;
}

struct Pair<T extends func()> {
    func(T) -> T run;
}

class Button {
    func() click;
    public func(int) -> bool accepts;
    final (func())? released;
    static func(string) log = show;
    static (func())[] hooks;
    constructor(func() click) { this.click = click; }
    func on(func(int) -> int handler) -> (func())? { return null; }
}

interface Source {
    func open(func(string) sink) -> func() -> string;
}

extern func each((func(int))[] items) -> void;

bool less = a < (b) > (c);
