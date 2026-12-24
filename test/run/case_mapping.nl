print(toUpper("Hello, World! 123"), " | ", toLower("Hello, World! 123"));
print(toUpper("straße ÿ µ ı ſ ǅ"), " | ", toLower("ÀÉÎ Ÿ ẞ İ Ǆ Ạ"));
print(toUpper("привіт ґєії"), " | ", toLower("ПРИВІТ ҐЄІЇ"));
print(toLower("ΣΑΣ"), " | ", toUpper("σας ΐ"));
print(toUpper("բարեւ և"), " | ", toLower("ԲԱՐԵՒ"));
print(toUpper("ａ ⓐ ἀ ԁ 😀 中"), " | ", toLower("Ａ Ⓐ Ἀ Ԁ 😀 中"));
print(toLower("ȺȺȺ"), " ", toLower("ȺȺȺ").byteLen(), " ", toUpper("ııı"), " ", toUpper("ııı").byteLen());
print("[", toUpper(""), toLower(""), "]");

string name = "Nickel";
for (int i = 0; i < 3; i++)
{
    name = toUpper(name + "-ї") + toLower(name);
}
print(name.len(), " ", name);
