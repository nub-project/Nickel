extern func nl_args_count() -> int;
extern func nl_arg(int index) -> string;
extern func nl_env_exists(string name) -> int;
extern func nl_env_get(string name) -> string;
extern func nl_exit(int code) -> void;

export func args() -> string[]
{
    string[] result;
    for (int i = 0; i < nl_args_count(); i += 1) { result.push(nl_arg(i)); }
    return result;
}

export func env(string name) -> string?
{
    if (nl_env_exists(name) == 0) { return null; }
    return nl_env_get(name);
}

export func exit(int code)
{
    nl_exit(code);
}
