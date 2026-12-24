import { nowMillis, monotonicNanos, sleep } from "std/time";

bool ordered = true;
int previous = monotonicNanos();
for (int i = 0; i < 100000; i += 1)
{
    int now = monotonicNanos();
    if (now < previous) { ordered = false; }
    previous = now;
}
print(ordered);

int start = monotonicNanos();
sleep(50);
print(monotonicNanos() - start >= 40000000);

sleep(0);
sleep(-1);
print(nowMillis() > 1600000000000);
print(nowMillis() < 10000000000000);
