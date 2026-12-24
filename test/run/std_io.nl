import { readFile, writeFile, appendFile, exists, removeFile, File } from "std/io";

func dumpLines(string path)
{
    File file = File.open(path, "r");
    try
    {
        string? line = file.readLine();
        while (line != null)
        {
            print("[", line, "]");
            line = file.readLine();
        }
        print("end ", file.readLine());
    }
    finally { file.close(); }
}

func roundTrip(string path)
{
    print(path, " exists ", exists(path));
    writeFile(path, "first\r\n\nпривіт, світ\n");
    appendFile(path, "last");
    print(path, " exists ", exists(path));
    dumpLines(path);
    print(readFile(path).byteLen());

    File out = File.open(path, "w");
    out.write("one ");
    out.writeLine("two");
    out.writeLine("three");
    out.close();
    out.close();

    File more = File.open(path, "a");
    more.writeLine("four");
    more.close();
    dumpLines(path);

    File source = File.open(path, "r");
    print(source.readLine());
    print(source.readAll());
    print("[", source.readAll(), "] ", source.readLine());
    source.close();

    writeFile(path, "");
    dumpLines(path);
    removeFile(path);
    print(path, " exists ", exists(path));
}

roundTrip("std_io.tmp");
roundTrip("файл_std_io.tmp");
