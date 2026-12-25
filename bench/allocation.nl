class Node
{
    public int value;
    public Node? next;
}

func run(int rounds) -> int
{
    int sum = 0;
    for (int round = 0; round < rounds; round++)
    {
        Node? head = null;
        for (int i = 0; i < 100; i++)
        {
            head = Node { value: i, next: head };
        }
        while (head != null)
        {
            sum += head.value;
            head = head.next;
        }
    }
    return sum;
}

print(run(100000));
