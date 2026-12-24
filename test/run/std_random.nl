import { Random, shuffle } from "std/random";

const int smallest = 0x8000000000000000;
const int largest = 0x7FFFFFFFFFFFFFFF;

// The range of every int gives the generator's raw output.
for (int seed in [42, -7])
{
    Random raw = new Random(seed);
    for (int i = 0; i < 5; i++) { print(raw.nextRange(smallest, largest)); }
}

Random r = new Random(42);
int[] small;
for (int i = 0; i < 8; i++) { small.push(r.nextInt(100)); }
print(small);

r = new Random(42);
int[] centred;
for (int i = 0; i < 8; i++) { centred.push(r.nextRange(-3, 3)); }
print(centred);

// Half of the draws are rejected for this max.
r = new Random(42);
for (int i = 0; i < 4; i++) { print(r.nextInt(0x4000000000000001)); }

r = new Random(42);
for (int i = 0; i < 4; i++) { print(r.nextRange(smallest, 0)); }

r = new Random(42);
for (int i = 0; i < 3; i++) { print(r.nextFloat()); }

r = new Random(42);
bool[] flips;
for (int i = 0; i < 8; i++) { flips.push(r.nextBool()); }
print(flips);

int[] numbers = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9];
shuffle(new Random(42), numbers);
print(numbers);

string[] words = ["a", "b", "c", "d", "e"];
shuffle(new Random(42), words);
print(words);

int[] none;
shuffle(r, none);
int[] one = [1];
shuffle(r, one);
print(none);
print(one);
print(r.nextRange(5, 5));
print(r.nextRange(largest, largest));

Random first = new Random(123);
Random second = new Random(123);
bool same = true;
for (int i = 0; i < 1000; i++)
{
    if (first.nextInt(1000000) != second.nextInt(1000000)) { same = false; }
}
print(same);

Random clock = Random.create();
bool inside = true;
for (int i = 0; i < 1000; i++)
{
    int x = clock.nextRange(10, 12);
    float f = clock.nextFloat();
    if (x < 10 || x > 12 || f < 0.0 || f >= 1.0) { inside = false; }
}
print(inside);

for (int max in [0, -1])
{
    try { r.nextInt(max); }
    catch (string e) { print(e); }
}
try { r.nextRange(2, 1); }
catch (string e) { print(e); }
