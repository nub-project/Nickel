// Appending copies the whole string, so this builds many medium strings rather than one huge one.
func run(int rounds) -> int
{
    int total = 0;
    for (int round = 0; round < rounds; round++)
    {
        string line = "";
        for (int i = 0; i < 500; i++)
        {
            line += `${i},`;
        }
        total += line.byteLen();
    }
    return total;
}

print(run(2000));
