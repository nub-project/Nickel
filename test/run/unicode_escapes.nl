string s = "\u{41}\u{44f}";
print(s.len(), s.byteLen(), s);
char c = '\u{1F600}';
print(c, "\u{1F600}".byteLen());
string t = `\u{44F}-${s}-\u{41}`;
print(t, t.byteLen());
print("".byteLen());

func size(string? text) -> int {
    return text?.byteLen() ?? -1;
}
print(size(null), size(s));

func byteLen(int x) -> int {
    return x;
}
print(byteLen(7));
