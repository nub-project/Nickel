func parts(string s, string separator) -> string {
    return `[${join(split(s, separator), "|")}]`;
}

func failsWith(func() body) -> bool {
    try {
        body();
    } catch (string message) {
        return true;
    }
    return false;
}

test "length, indexing and substring count characters" {
    string s = "Привіт";
    assertEqual(6, s.len());
    assertEqual(12, s.byteLen());
    assertEqual('в', s[3]);
    assertEqual("иві", substring(s, 2, 3));
    assertEqual("", substring(s, 6, 0));
    assert(failsWith(() => {
        substring(s, 4, 3);
    }));
    assert(failsWith(() => {
        substring(s, -1, 1);
    }));
}

test "indexOf, contains, startsWith and endsWith" {
    string s = "мама мила";
    assertEqual(0, indexOf(s, "ма"));
    assertEqual(5, indexOf(s, "ми"));
    assertEqual(-1, indexOf(s, "рама"));
    assertEqual(0, indexOf(s, ""));
    assert(contains(s, "ма ми"));
    assert(!contains(s, "Мама"));
    assert(startsWith(s, "мам"));
    assert(!startsWith(s, "ама"));
    assert(endsWith(s, "ила"));
    assert(!endsWith("ла", "мила"));
    assert(contains("", "") && startsWith("a", "") && endsWith("a", ""));
}

test "repeat" {
    assertEqual("ababab", repeat("ab", 3));
    assertEqual("", repeat("ab", 0));
    assertEqual("", repeat("", 5));
    assert(failsWith(() => {
        repeat("a", -1);
    }));
}

test "trim removes Unicode white space at both ends" {
    assertEqual("a b", trim("  a b \t\r\n"));
    assertEqual("Київ", trim("\u{00A0}\u{3000}Київ\u{2003}\u{2028}"));
    assertEqual("", trim("   "));
    assertEqual("", trim(""));
    assertEqual(3, trim("\u{200B}a\u{FEFF}").len());
}

test "replace every occurrence from the left" {
    assertEqual("f00 b0x", replace("foo box", "o", "0"));
    assertEqual("ba", replace("aaa", "aa", "b"));
    assertEqual("aaaaaa", replace("aaa", "a", "aa"));
    assertEqual("abc", replace("abc", "", "x"));
    assertEqual("", replace("", "a", "x"));
    assertEqual("ab", replace("а-ab", "а-", ""));
}

test "split and join" {
    assertEqual("[a|b|c]", parts("a,b,c", ","));
    assertEqual("[|a||]", parts(",a,,", ","));
    assertEqual(4, split(",a,,", ",").len());
    assertEqual("[а|б]", parts("а::б", "::"));
    assertEqual("[ї|ж|а|к]", parts("їжак", ""));
    assertEqual(1, split("", ",").len());
    assertEqual("", split("", ",")[0]);
    assertEqual("[abc]", parts("abc", ","));
    string[] none = [];
    assertEqual("", join(none, ","));
    assertEqual("one", join(["one"], ", "));
}

test "toUpper and toLower" {
    assertEqual("ПРИВІТ ҐАНОК ABC 1", toUpper("Привіт ґанок abc 1"));
    assertEqual("їжак éøω", toLower("ЇЖАК ÉØΩ"));
    assertEqual("σασ", toLower("ΣΑΣ"));
    assertEqual("ß", toUpper("ß"));
}

test "comparison and the common methods" {
    assert("abc" < "abd");
    assert("ab" < "abc");
    assert("z" < "а");
    assert("a".compareTo("b") < 0);
    assert("b".compareTo("a") > 0);
    assertEqual(0, "ї".compareTo("ї"));
    assert("ї".equals("ї"));
    assertEqual(("a" + "b").hashCode(), "ab".hashCode());
    assertEqual("ab", "ab".toString());
}

test "conversion to numbers" {
    assertEqual(-42, toInt("-42"));
    assertEqual(2.5, toFloat("2.5"));
    assert(failsWith(() => {
        toInt("abc");
    }));
    assert(failsWith(() => {
        toFloat("");
    }));
}
