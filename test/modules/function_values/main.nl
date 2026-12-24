import { twice, combine, pick, chosen as preset } from "./math.nl";

func local(int x) -> int { return x + 1; }

var imported = twice;
print(imported(5), " ", combine(5, twice), " ", combine(5, local));
print(pick()(1), " ", local(1), " ", preset(21));
(func(int) -> int)[] all = [twice, local, pick(), preset];
for (var f in all) { print(f(7)); }
