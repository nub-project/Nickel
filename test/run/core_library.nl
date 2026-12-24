class Stringable {
    public int n;
}

class Dog {
    public string name;
}

func contains(int a, int b) -> bool { return a == b; }

int[] xs = [1, 2, 3];
int[3] fixed = [4, 5, 6];
string[] names = ["a", "b"];
print(xs.contains(2), " ", xs.contains(9), " ", xs.indexOf(3), " ", xs.indexOf(9));
print(fixed.contains(6), " ", fixed.indexOf(4), " ", fixed.indexOf(1));
print(names.contains("b"), " ", names.indexOf("a"), " ", names.indexOf("z"));
print([1, 2, 3].contains(2), " ", [1.5, 2.5].indexOf(2.5), " ", [true].contains(false));
Dog rex = Dog { name: "rex" };
Dog[] dogs = [rex];
print(dogs.contains(rex), " ", dogs.contains(Dog { name: "rex" }), " ", dogs.indexOf(rex));
int[][] nested = [[1], [2]];
print(nested.contains(nested[1]), " ", nested.indexOf([2]));
print(contains(1, 1), " ", contains(1, 2), " ", indexOf("hello", "l"));
Stringable s = Stringable { n: 4 };
print(s.n);
