func configure(string name, int width, int height, bool visible) -> void {
    int[] values = [width, height, width + height, width - height];
    Point p = Point { x: width, y: height, label: name };
    print(join(prefix(name), suffix(name, width, height), ", "));
    if (width > 0 && height > 0 && visible && name != "something long") {
    }
    xs.forEach((value) => { print(value); });
    Map<string, int> m = build<string, int>(name, width);
    var s = switch (width) { case 1, 2: "a", default: "bbbbbbbbbbbbbbbbbbbbbb" };
}
