// Run with NL_HEAP_LIMIT set; the loops are bounded so that without it the test only prints wrong results.
struct Named
{
    public string name;
    public int[50000] values; // too big for whatever room is left
}

string[] keep;

func chunk() -> string
{
    return repeat("x", 100000);
}

func fill() -> void
{
    for (int i = 0; i < 1000; i++)
    {
        keep.push(chunk());
    }
}

func release() -> void
{
    for (int i = 0; i < keep.len(); i++)
    {
        keep[i] = "";
    }
    keep = [];
}

for (int round = 0; round < 2; round++)
{
    try
    {
        fill();
        print("not reached");
    }
    catch (string e)
    {
        print(e, " ", keep.len() > 10);
    }
    finally
    {
        release();
    }
    keep.push(chunk());
    print("allocated again ", keep[0].len());
    release();
}

// Small allocations fail too, and so do the zero values of locals. Filling with chunks first
// leaves room for only a few thousand nodes, which keeps stress mode fast.
class Node
{
    public Node? next;
    public int value;
}

try
{
    fill();
}
catch (string e)
{
    print("filled");
}
Node? head = null;
int count = 0;
try
{
    for (int i = 0; i < 1000000; i++)
    {
        Node node = Node { value: i };
        node.next = head;
        head = node;
        count++;
    }
}
catch (string e)
{
    print(e, " ", count > 100);
    try
    {
        Named one;
        print("not reached");
    }
    catch (string again)
    {
        print("struct: ", again);
    }
    try
    {
        Named[3] several;
        print("not reached");
    }
    catch (string again)
    {
        print("array: ", again);
    }
    head = null;
}
release();

try
{
    int[] numbers = [];
    for (int i = 0; i < 100000000; i++)
    {
        numbers.push(i);
    }
}
catch (string e)
{
    print("push: ", e);
}

fill_and_print();
func fill_and_print() -> void
{
    try
    {
        fill();
    }
    catch (string e)
    {
        try
        {
            print("not reached ", keep);
        }
        catch (string again)
        {
            print("print: ", again);
        }
        release();
    }
}

Named[2] names;
print(names[1].name, names[1].values.len(), "done");
