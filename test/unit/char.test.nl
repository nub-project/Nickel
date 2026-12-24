func failsWith(int point) -> bool {
    try {
        charFromCodePoint(point);
    } catch (string message) {
        return true;
    }
    return false;
}

test "isLetter" {
    assert('a'.isLetter() && 'Z'.isLetter() && 'ї'.isLetter() && 'Ω'.isLetter() && 'ß'.isLetter());
    assert(!'1'.isLetter() && !' '.isLetter() && !'_'.isLetter() && !'×'.isLetter() && !'中'.isLetter());
}

test "isDigit is true for every Unicode decimal digit" {
    assert('0'.isDigit() && '9'.isDigit() && '٣'.isDigit() && '５'.isDigit() && '\u{1D7FF}'.isDigit());
    assert(!'a'.isDigit() && !'²'.isDigit() && !'-'.isDigit());
}

test "isWhitespace" {
    assert(' '.isWhitespace() && '\t'.isWhitespace() && '\n'.isWhitespace());
    assert('\u{A0}'.isWhitespace() && '\u{2028}'.isWhitespace() && '\u{3000}'.isWhitespace());
    assert(!'a'.isWhitespace() && !'\u{200B}'.isWhitespace());
}

test "isUpper and isLower" {
    assert('A'.isUpper() && 'Є'.isUpper() && !'A'.isLower());
    assert('a'.isLower() && 'є'.isLower() && !'a'.isUpper());
    assert(!'1'.isUpper() && !'1'.isLower());
    assert(!'\u{1C5}'.isUpper() && !'\u{1C5}'.isLower());
}

test "codePoint and charFromCodePoint" {
    assertEqual(65, 'A'.codePoint());
    assertEqual(0x457, 'ї'.codePoint());
    assertEqual(128512, '😀'.codePoint());
    assertEqual('ї', charFromCodePoint(0x457));
    assertEqual(0x10FFFF, charFromCodePoint(0x10FFFF).codePoint());
    assertEqual(0, charFromCodePoint(0).codePoint());
    assert(failsWith(-1));
    assert(failsWith(0xD800));
    assert(failsWith(0xDFFF));
    assert(failsWith(0x110000));
    assert(failsWith(0x100000041));
}

test "the common methods of char" {
    assert('a'.compareTo('b') < 0);
    assert('а'.compareTo('z') > 0);
    assert('x'.equals('x'));
    assertEqual('x'.hashCode(), charFromCodePoint(120).hashCode());
    assertEqual("ї", 'ї'.toString());
}
