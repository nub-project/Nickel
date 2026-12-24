string text = "Привіт, світе";
print(contains(text, "віт"), " ", contains(text, "Віт"), " ", contains("hello", "ell"), " ", contains("he", "hello"));
print(contains("", ""), " ", contains("a", ""), " ", contains("", "a"));
print(startsWith(text, "Прив"), " ", startsWith(text, "світ"), " ", startsWith("hello", "he"), " ", startsWith("he", "hello"));
print(startsWith("", ""), " ", startsWith("a", ""), " ", startsWith("", "a"));
print(endsWith(text, "світе"), " ", endsWith(text, "Привіт"), " ", endsWith("hello", "lo"), " ", endsWith("lo", "hello"));
print(endsWith("", ""), " ", endsWith("a", ""), " ", endsWith("", "a"));

print("[", trim("  hello \t\r\n"), "]");
print("[", trim("\u{00A0}\u{3000} Київ і Львів \u{2003}\u{2028}"), "]");
print("[", trim("   \n "), "][", trim(""), "][", trim("x"), "]");
print(trim("\u{200B}a\u{FEFF}").len());

print(replace("hello world", "o", "0"));
print(replace("мама мила раму", "ма", "та"));
print(replace("aaa", "aa", "b"), " ", replace("aaaa", "aa", "b"), " ", replace("ababa", "aba", "x"));
print(replace("aaa", "a", "aa"), " ", replace("кіт і кіт", "кіт", "собака"));
print("[", replace("а-б-в", "-", ""), "][", replace("ааа", "а", ""), "]");
print("[", replace("abc", "", "x"), "][", replace("", "", "x"), "][", replace("", "a", "x"), "][", replace("ab", "abc", "x"), "]");

string built = "";
for (int i = 0; i < 20; i += 1) {
    built = replace(trim(` ${built}ї `), "її", "їє");
}
print(built, " ", startsWith(built + "a", built), " ", endsWith("a" + built, built));
