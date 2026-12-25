// The file holds overlong forms, a surrogate, a value above U+10FFFF and a cut sequence.
import { readFile } from "std/io";

string text = readFile("test/run/bad_utf8.bin");
print(text.len(), " ", text.byteLen());
print(text);
