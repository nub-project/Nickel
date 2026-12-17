func fnv1a(int[] bytes) -> int {
    int h = 0xcbf29ce484222325;
    for (int i = 0; i < bytes.len(); i++) {
        h = (h ^ bytes[i]).wrappingMul(0x100000001b3);
    }
    return h;
}

int min = 0x8000000000000000;
int max = 0x7FFFFFFFFFFFFFFF;
print(fnv1a([97]) == 0xaf63dc4c8601ec8c);
print(min.wrappingNeg() == min, " ", 5.wrappingNeg(), " ", 0.wrappingNeg());
print(max.wrappingAdd(1) == min, " ", min.wrappingSub(1) == max, " ", max.wrappingMul(2));
print((-1).shiftRightUnsigned(63), " ", (-1).shiftRightUnsigned(0) == -1, " ", 256.shiftRightUnsigned(4));
print(1.rotateLeft(63) == min, " ", min.rotateLeft(1), " ", 1.rotateLeft(64), " ", 1.rotateLeft(-1) == min);
print(1.rotateRight(1) == min, " ", 3.rotateRight(65) == min.wrappingAdd(1), " ", 8.rotateRight(3));
print(0.bitCount(), " ", 255.bitCount(), " ", (-1).bitCount(), " ", min.bitCount());
try { print(max + 1); } catch (string e) { print("caught ", e); }
try { print(min - 1); } catch (string e) { print("caught ", e); }
try { print(max * 2); } catch (string e) { print("caught ", e); }
try { print(1.shiftRightUnsigned(64)); } catch (string e) { print("caught ", e); }
