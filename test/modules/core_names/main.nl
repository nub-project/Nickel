import { Map, AssertionError } from "./shapes.nl";

func first<Entry>(Entry[] xs) -> Entry
{
    return xs[0];
}

int Set = 2;
Set++;
int[] Stringable = [Set];
Map m = Map { size: first(Stringable) };
print(m.size + AssertionError());
for (int Comparable in Stringable)
{
    print(Comparable);
}
