const int MASK = 0xF0;

func name(int n) -> string {
    switch (n) {
        case 0x1: { return "one"; }
        case 0b10, 0xFF: { return "two or byte"; }
        default: { return "other"; }
    }
}

print(0xFF, " ", 0b1010, " ", 0xFFFFFFFFFFFFFFFF, " ", 0x8000000000000000, " ", 0x7FFFFFFFFFFFFFFF);
print(0b1111111111111111111111111111111111111111111111111111111111111111);
print(MASK, " ", 0xff + 0b1, " ", -0x10);
int[0b11] xs;
print(xs.len());
print(name(1), " ", name(2), " ", name(255), " ", name(3));
