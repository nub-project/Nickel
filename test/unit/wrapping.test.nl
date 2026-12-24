const int smallest = 0x8000000000000000;
const int largest = 0x7FFFFFFFFFFFFFFF;

func failsWith(string expected, func() body) -> bool {
    try {
        body();
    } catch (string message) {
        return message == expected;
    }
    return false;
}

test "wrappingAdd and wrappingSub" {
    assertEqual(smallest, largest.wrappingAdd(1));
    assertEqual(largest, smallest.wrappingSub(1));
    assertEqual(5, 2.wrappingAdd(3));
    assertEqual(-1, 2.wrappingSub(3));
}

test "wrappingMul and wrappingNeg" {
    assertEqual(-2, largest.wrappingMul(2));
    assertEqual(smallest, smallest.wrappingMul(-1));
    assertEqual(smallest, smallest.wrappingNeg());
    assertEqual(-5, 5.wrappingNeg());
    assertEqual(0, 0.wrappingNeg());
}

test "shiftRightUnsigned" {
    assertEqual(1, (-1).shiftRightUnsigned(63));
    assertEqual(-1, (-1).shiftRightUnsigned(0));
    assertEqual(16, 256.shiftRightUnsigned(4));
    assert(failsWith("shift count out of range", () => {
        1.shiftRightUnsigned(64);
    }));
    assert(failsWith("shift count out of range", () => {
        1.shiftRightUnsigned(-1);
    }));
}

test "rotations take the count modulo 64" {
    assertEqual(smallest, 1.rotateLeft(63));
    assertEqual(1, smallest.rotateLeft(1));
    assertEqual(1, 1.rotateLeft(64));
    assertEqual(2, 1.rotateLeft(65));
    assertEqual(smallest, 1.rotateLeft(-1));
    assertEqual(smallest, 1.rotateRight(1));
    assertEqual(1, 8.rotateRight(3));
    assertEqual(8, 8.rotateRight(0));
    assertEqual(2, 1.rotateRight(-1));
}

test "bitCount" {
    assertEqual(0, 0.bitCount());
    assertEqual(8, 255.bitCount());
    assertEqual(64, (-1).bitCount());
    assertEqual(1, smallest.bitCount());
}

test "the ordinary operators still overflow" {
    assert(failsWith("integer overflow", () => {
        print(largest + 1);
    }));
    assert(failsWith("integer overflow", () => {
        print(smallest - 1);
    }));
    assert(failsWith("integer overflow", () => {
        print(largest * 2);
    }));
}
