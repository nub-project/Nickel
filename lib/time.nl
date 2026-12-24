extern func nl_time_millis() -> int;
extern func nl_time_monotonic_nanos() -> int;
extern func nl_time_sleep(int ms) -> void;

export func nowMillis() -> int
{
    return nl_time_millis();
}

export func monotonicNanos() -> int
{
    return nl_time_monotonic_nanos();
}

export func sleep(int ms)
{
    nl_time_sleep(ms);
}
