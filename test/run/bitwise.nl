struct Flags {
    public int bits;
}

func shiftBy(int a, int n) -> int {
    return a << n;
}

func shiftRight(int a, int n) -> int {
    return a >> n;
}

int a = 12;
int b = 10;
print(a & b, " ", a | b, " ", a ^ b, " ", ~a, " ", ~0);
print(a & b == 8);
print((a & b) == 8);
print(a | b == 14, " ", 1 | 2 ^ 3 & 4);
print(1 << 2 + 1, " ", 1 << 62, " ", 1 << 63, " ", 1 << 0);
print(-16 >> 2, " ", -1 >> 63, " ", 16 >> 2, " ", 0x7FFFFFFFFFFFFFFF >> 62);
print(a < b | 1, " ", a + b & 3, " ", -a & 0xFF);
int[] xs = [1, 2, 4];
xs[1] <<= 3;
xs[2] |= 1;
xs[0] ^= 7;
print(xs[0], " ", xs[1], " ", xs[2]);
Flags f = Flags { bits: 5 };
f.bits &= 4;
f.bits <<= 2;
f.bits |= 1;
f.bits >>= 1;
f.bits ^= 0xF;
print(f.bits);
int c = 255;
c &= 15;
c >>= 2;
c <<= 3;
print(c);
print(true && false || true);
int[] counts = [5];
try { print(shiftBy(1, 64)); } catch (string e) { print("caught ", e); }
try { print(shiftBy(1, -1)); } catch (string e) { print("caught ", e); }
try { print(shiftRight(1, 100)); } catch (string e) { print("caught ", e); }
try { counts[0] <<= 64; } catch (string e) { print("caught ", e); }
try { f.bits >>= -5; } catch (string e) { print("caught ", e); }
print(shiftBy(1, 63), " ", shiftRight(-8, 63));
