import { readFile, writeFile, appendFile, exists, removeFile, File, IoError } from "std/io";

const string PATH = "std_io_errors.tmp";

try { File.open("немає.tmp", "r"); print("unreachable"); }
catch (string e) { print("string ", e); }
catch (IoError e) { print(startsWith(e.message, "cannot open 'немає.tmp': ")); }

try { readFile("немає.tmp"); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot open 'немає.tmp': ")); }
try { writeFile("немає/a.tmp", "x"); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot open 'немає/a.tmp': ")); }
try { appendFile("немає/a.tmp", "x"); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot open 'немає/a.tmp': ")); }
try { removeFile("немає.tmp"); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot remove 'немає.tmp': ")); }
print(exists("немає.tmp"));

try { File.open(PATH, "rw"); print("unreachable"); }
catch (IoError e) { print(e); }

File closed = File.open(PATH, "w");
closed.close();
closed.close();
try { closed.readLine(); print("unreachable"); } catch (IoError e) { print(e); }
try { closed.readAll(); print("unreachable"); } catch (IoError e) { print(`${e}`); }
try { closed.write("x"); print("unreachable"); } catch (IoError e) { print(e.message); }
try { closed.writeLine("x"); print("unreachable"); } catch (IoError e) { print(e.toString()); }

File reader = File.open(PATH, "r");
try { reader.write("x"); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot write file")); }
reader.close();

File writer = File.open(PATH, "w");
try { writer.readAll(); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot read file")); }
try { writer.readLine(); print("unreachable"); }
catch (IoError e) { print(startsWith(e.message, "cannot read file")); }
writer.close();

removeFile(PATH);
print(exists(PATH));

readFile("немає.tmp");
