func main() {
    float f = 1.5;
    string s = "a";
    bool b = true;
    int i = 1;
    print(f & 1);
    print(1 | f);
    print(s ^ s);
    print(b << 1);
    print(i >> b);
    print(~f);
    print(~b);
    f &= 1;
    i |= 1.5;
    s ^= s;
    b <<= 1;
    i >>= s;
}
