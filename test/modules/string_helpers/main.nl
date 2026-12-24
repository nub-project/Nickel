import { replace, strip } from "./text.nl";

func startsWith(int n) -> int { return n + 1; }

func apply(func(int) -> int trim) -> int {
    return trim(4);
}

print(replace(1, 2), " ", strip("  ok  "), " ", startsWith(1));
func(int) -> int f = startsWith;
print(f(2), " ", apply((x) => x * 3));
string trim = " кіт ";
bool contains = contains(trim, "іт");
print(contains, " [", trim, "]");
