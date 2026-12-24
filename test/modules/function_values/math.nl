export func twice(int x) -> int { return x * 2; }
export func combine(int a, func(int) -> int f) -> int { return f(a); }
func local(int x) -> int { return x + 100; }
export func pick() -> func(int) -> int { return local; }
export const func(int) -> int chosen = twice;
