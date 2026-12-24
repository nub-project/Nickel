func show(string s, string separator) {
    string[] parts = split(s, separator);
    print(parts.len(), " [", join(parts, "]["), "] ", join(parts, separator) == s);
}

show("a,b,c", ",");
show("", ",");
show(",", ",");
show("a,,b", ",");
show(",a,", ",");
show("abc", ",");
show("Київ, Львів, Одеса", ", ");
show("раз і два і три", " і ");
show("aaa", "aa");
show("ab", "abc");
show("Їжак 𝄞!", "");
show("", "");

string[] none = [];
print("[", join(none, ", "), "][", join(["solo"], ", "), "]");

string[] parts = split("one two", " ");
parts.push("three");
print(join(parts, "+"));

string built = "a";
for (int i = 0; i < 20; i += 1) {
    built = join(split(` ${built},ї `, ""), "");
}
print(split(built, ",").len(), " ", join(split(built, ","), ",") == built);
