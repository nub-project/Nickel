extern func nl_file_open(string path, string mode) -> int;
extern func nl_file_read_line(int handle) -> string;
extern func nl_file_read_all(int handle) -> string;
extern func nl_file_at_end(int handle) -> int;
extern func nl_file_write(int handle, string text) -> void;
extern func nl_file_flush(int handle) -> void;
extern func nl_file_close(int handle) -> void;
extern func nl_file_exists(string path) -> int;
extern func nl_file_remove(string path) -> void;

func save(string path, string mode, string text)
{
    int file = nl_file_open(path, mode);
    nl_file_write(file, text);
    nl_file_close(file);
}

func load(string path) -> string
{
    int file = nl_file_open(path, "r");
    string text = nl_file_read_all(file);
    nl_file_close(file);
    return text;
}

func dumpLines(string path)
{
    int file = nl_file_open(path, "r");
    while (nl_file_at_end(file) == 0) { print("[", nl_file_read_line(file), "]"); }
    print("end [", nl_file_read_line(file), "]");
    nl_file_close(file);
}

func roundTrip(string path)
{
    if (nl_file_exists(path) == 1) { nl_file_remove(path); }
    print(path, " exists ", nl_file_exists(path));
    save(path, "w", "first\r\n\nпривіт, світ\n");
    save(path, "a", "last");
    print(path, " exists ", nl_file_exists(path));
    dumpLines(path);
    print(load(path).byteLen());
    save(path, "w", "replaced");
    print(load(path));
    nl_file_remove(path);
    print(path, " exists ", nl_file_exists(path));
}

roundTrip("io_runtime.tmp");
roundTrip("тимчасовий_файл.tmp");

// A file that is already there, so a wrongly encoded path cannot agree with itself.
print(nl_file_exists("test/modules/кирилиця/main.expected"));
print(load("test/modules/кирилиця/main.expected").len() > 0);

string long = repeat("ї", 5000);
save("io_runtime.tmp", "w", long);
int file = nl_file_open("io_runtime.tmp", "r");
print(nl_file_read_line(file) == long);
nl_file_close(file);
nl_file_close(file);

try { nl_file_read_line(file); print("unreachable"); } catch (string e) { print(e); }
try { nl_file_write(99, "x"); print("unreachable"); } catch (string e) { print(e); }
try { nl_file_flush(-1); print("unreachable"); } catch (string e) { print(e); }
try { nl_file_open("io_runtime.tmp", "rw"); print("unreachable"); } catch (string e) { print(e); }
try { nl_file_open("немає.tmp", "r"); print("unreachable"); } catch (string e) { print(e); }
try { nl_file_remove("немає.tmp"); print("unreachable"); } catch (string e) { print(e); }
string missing = repeat("я", 150);
try { nl_file_open("немає/" + missing, "r"); print("unreachable"); } catch (string e) { print(contains(e, missing)); }

int reader = nl_file_open("io_runtime.tmp", "r");
try { nl_file_write(reader, "x"); print("unreachable"); } catch (string e) { print(startsWith(e, "cannot write file")); }
nl_file_close(reader);
int writer = nl_file_open("io_runtime.tmp", "w");
try { nl_file_read_all(writer); print("unreachable"); } catch (string e) { print(startsWith(e, "cannot read file")); }
nl_file_write(writer, "kept");
nl_file_flush(writer);
print(load("io_runtime.tmp"));
nl_file_close(writer);
nl_file_remove("io_runtime.tmp");
