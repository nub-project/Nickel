enum Color
{
    Red,
    Green,
    Blue
}

Set<int> numbers = new Set<int>();
print(numbers.len(), " ", numbers.has(1), " ", numbers.remove(1), " ", numbers.items().len());
print(numbers.add(3), " ", numbers.add(1), " ", numbers.add(2), " ", numbers.add(1));
print(numbers.len(), " ", numbers.has(1), " ", numbers.has(4));
for (int n in numbers.items()) { print(n); }
print(numbers.remove(1), " ", numbers.remove(1), " ", numbers.has(1), " ", numbers.len());
print(numbers.add(1));
for (int n in numbers.items()) { print(n); }
numbers.clear();
print(numbers.len(), " ", numbers.has(3), " ", numbers.add(3), " ", numbers.len());

Set<string> words = new Set<string>();
string[] text = ["the", "cat", "sat", "on", "the", "mat", "the", "end"];
for (string word in text) { words.add(word); }
print(words.len(), " ", words.has("cat"), " ", words.has("dog"));
for (string word in words.items()) { print(word); }

Set<Color> colors = new Set<Color>();
print(colors.add(Color.Blue), " ", colors.add(Color.Red), " ", colors.add(Color.Blue));
print(colors.len(), " ", colors.has(Color.Red), " ", colors.has(Color.Green));
for (Color c in colors.items()) { print(c); }
print(colors.remove(Color.Blue), " ", colors.has(Color.Blue), " ", colors.len());

Set<int> big = new Set<int>();
for (int i = 0; i < 10000; i++) { big.add(i % 5000); }
for (int i = 0; i < 5000; i += 2) { big.remove(i); }
int[] odd = big.items();
print(big.len(), " ", odd[0], " ", odd[1], " ", odd[2499]);
