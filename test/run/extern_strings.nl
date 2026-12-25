// C functions that return NULL, a pointer into the middle of a character, or a buffer they reuse.
extern func strstr(string text, string needle) -> string;
extern func strchr(string text, int byte) -> string;
extern func strerror(int code) -> string;

try { print(strstr("abc", "x")); print("unreachable"); } catch (string e) { print(e); }
print(strstr("abc", "b"));

string half = strchr("ї€", 151);
print(half.len(), " ", half.byteLen(), " ", toUpper(half));
string continuations = repeat(strchr("😀", 159), 1000);
print(toUpper(continuations).byteLen());

string first = strerror(2);
string second = strerror(13);
print(first, " | ", second);

func(string, string) -> string find = strstr;
try { print(find("abc", "x")); print("unreachable"); } catch (string e) { print(e); }
func(int) -> string describe = strerror;
string kept = describe(2);
describe(13);
print(kept, " | ", find("abc", "c"));
