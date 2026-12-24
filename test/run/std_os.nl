import { args, env, exit } from "std/os";

print(args().len());
print(env("NL_OS_TEST") ?? "missing");
print(env("NL_OS_MISSING") ?? "missing");
try
{
    print("before exit");
    exit(0);
}
finally
{
    print("finally must not run");
}
