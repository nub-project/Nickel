---
title: Nullable types
description: null is opt-in and checked.
sidebar:
  order: 15
---

`T` never holds `null`. `T?` may: `int?`, `string?`, `Node?`, `int[]?`. In `Node?[]` the elements may be `null`.

A nullable value is read with `?.`, with `??`, or after a check.

```nl
class Node {
    public int value;
    public Node? next;
}

Node tail = Node { value: 2 };
Node head = Node { value: 1, next: tail };

print(head.next?.value);
print(tail.next?.value ?? 0);

func sum(Node? start) -> int {
    int total = 0;
    Node? node = start;
    while (node != null) {
        total += node.value;
        node = node.next;
    }
    return total;
}

print(sum(head));
```

Inside `if (x != null)` and `while (x != null)`, after `if (x == null) { return; }`, and on the right of `&&` and `||`, the variable counts as `T`.

This narrowing works for local variables and parameters, and for top-level variables until a function is called. Fields and list elements are not narrowed: copy them into a variable first.

```nl
func describe(string? name) -> string {
    if (name == null) { return "nobody"; }
    return "hello, " + name;
}

print(describe(null));
print(describe("Ann"));
```
