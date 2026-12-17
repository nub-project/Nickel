func main() {
    int a = 6;
    int b = 3;
    print(a & b == 2);
    print(a | b ^ a & b);
    print(1 << 2 + 1);
    print(~a + 1, -~a);
    print(a < b | 1);
    print(a && b || a ?? b);
    a &= 1;
    a |= 2;
    a ^= 3;
    a <<= 4;
    a >>= 1;
    xs[0] >>= 2;
    p.x <<= 2;
}
