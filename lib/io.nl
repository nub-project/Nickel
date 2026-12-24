extern func nl_file_open(string path, string mode) -> int;
extern func nl_file_read_line(int handle) -> string;
extern func nl_file_read_all(int handle) -> string;
extern func nl_file_at_end(int handle) -> int;
extern func nl_file_write(int handle, string text) -> void;
extern func nl_file_close(int handle) -> void;
extern func nl_file_exists(string path) -> int;
extern func nl_file_remove(string path) -> void;

export class IoError
{
    public string message;

    public constructor(string message) { this.message = message; }

    public func toString() -> string { return this.message; }
}

export class File
{
    int handle;

    constructor(int handle) { this.handle = handle; }

    public static func open(string path, string mode) -> File
    {
        try { return new File(nl_file_open(path, mode)); }
        catch (string e) { throw new IoError(e); }
    }

    public func readLine() -> string?
    {
        try
        {
            if (nl_file_at_end(this.handle) == 1) { return null; }
            return nl_file_read_line(this.handle);
        }
        catch (string e) { throw new IoError(e); }
    }

    public func readAll() -> string
    {
        try { return nl_file_read_all(this.handle); }
        catch (string e) { throw new IoError(e); }
    }

    public func write(string text)
    {
        try { nl_file_write(this.handle, text); }
        catch (string e) { throw new IoError(e); }
    }

    public func writeLine(string text) { this.write(text + "\n"); }

    public func close()
    {
        try { nl_file_close(this.handle); }
        catch (string e) { throw new IoError(e); }
    }
}

export func readFile(string path) -> string
{
    File file = File.open(path, "r");
    try { return file.readAll(); }
    finally { file.close(); }
}

export func writeFile(string path, string text)
{
    File file = File.open(path, "w");
    try { file.write(text); }
    finally { file.close(); }
}

export func appendFile(string path, string text)
{
    File file = File.open(path, "a");
    try { file.write(text); }
    finally { file.close(); }
}

export func exists(string path) -> bool
{
    return nl_file_exists(path) == 1;
}

export func removeFile(string path)
{
    try { nl_file_remove(path); }
    catch (string e) { throw new IoError(e); }
}
