interface Shape { func area() -> int; }
func biggest<T extends Shape, U extends Box<T>>(T a, U b) -> T { return a; }
class Box<T extends Comparable<T>> { }
struct Slot<T extends Shape> { }
interface Source<T extends Shape> { }
