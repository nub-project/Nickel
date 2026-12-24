func test(string name) -> int {
    return name.len();
}

class Box {
    public int test;
}

int n = test("a");
test("b");
Box test2 = Box { test: n };
print(test2.test);
