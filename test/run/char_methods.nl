func describe(char c) -> void
{
    print(c.codePoint(), " ", c.isLetter(), " ", c.isDigit(), " ", c.isWhitespace(), " ", c.isUpper(), " ",
          c.isLower());
}

string text = "Az Яї Ωλ Ա7٣５ ß ǅ İ ª × ҂ ԁ 中 😀";
for (int i = 0; i < text.len(); i++)
{
    describe(text[i]);
}
describe('\t');
describe('\u{A0}');
describe('\u{2028}');
describe('\u{1D7FF}');

string letters = "";
string other = "";
for (char c in "Привіт, World 2025! 😀")
{
    if (c.isLetter()) { letters += c.toString(); }
    if (!c.isLetter() && !c.isWhitespace()) { other += c.toString(); }
}
print(letters, " | ", other);

int[] points = [0, 65, 1103, 0xD7FF, 0xE000, 128512, 0x10FFFF];
for (int point in points)
{
    print(charFromCodePoint(point).codePoint() == point);
}
print(charFromCodePoint(1071), charFromCodePoint('a'.codePoint() + 1), charFromCodePoint(128512));

int[] bad = [-1, 0xD800, 0xDFFF, 0x110000, 4294967361];
for (int point in bad)
{
    try
    {
        print(charFromCodePoint(point));
    }
    catch (string message)
    {
        print(message);
    }
}
