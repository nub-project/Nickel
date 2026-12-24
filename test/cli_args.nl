import { args, env, exit } from "std/os";

string[] given = args();
if (given.len() > 0 && given[0] == "fail")
{
    print("before error");
    int[] empty;
    print(empty[0]);
}
for (string a in given) { print(`[${a}]`); }
string? blank = env("NL_OS_EMPTY");
if (blank != null) { print(`empty variable: '${blank}'`); }
if (given.len() > 0) { exit(3); }
