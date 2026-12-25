// The message of a failed conversion is cut to a fixed length, which here falls inside a character.
func message(string text) -> string
{
    try { toInt(text); }
    catch (string e) { return e; }
    return "";
}

string cut = message(repeat("😀", 100));
print(cut.len(), " ", cut.byteLen(), " ", toUpper(cut).byteLen());
