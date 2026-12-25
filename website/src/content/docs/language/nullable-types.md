---
title: Nullable types
description: Values that may be missing, and how the compiler makes you handle them.
sidebar:
  order: 11
---

A `string` always holds a string. To say that a value may be missing, add `?`: `string?` holds a string or `null`. The compiler then refuses to treat it as a string until you have dealt with the missing case.

```text
string? name = null;
print(name.len());
// error: cannot use 'len' on a value of 'string?', it may be null:
//        use '?.', '??' or check it with '!= null' first
```

## Three ways to handle it

```nl run
func describe(string? name) {
    // 1. ?. does the access only when there is a value
    print(name?.len());
    // 2. ?? supplies a fallback
    print(name ?? "anonymous");
    // 3. after a check, the variable is a plain string
    if (name != null) {
        print("hello, ", name, " (", name.len(), ")");
    }
}

describe("Ann");
describe(null);
```

```text
3
Ann
hello, Ann (3)
null
anonymous
```

An early return works as a check too, and keeps the rest of the function flat:

```nl run
func initial(string? name) -> char {
    if (name == null) { return '?'; }
    return name[0];
}

print(initial("Bob"), " ", initial(null));
```

```text
B ?
```

## What the compiler can follow

A check narrows local variables and parameters: inside `if (x != null)` and `while (x != null)`, after `if (x == null) { return; }`, and on the right of `&&` and `||`. It stops at an assignment that could store `null` again. Top-level variables are narrowed until the next function call, which might change them.

Fields and list elements are never narrowed. Copy them into a local first:

```nl run
class Node {
    public int value;
    public Node? next;
}

Node list = Node { value: 1, next: Node { value: 2 } };

int total = 0;
Node? node = list;
while (node != null) {
    total += node.value;
    node = node.next;
}
print(total);
print(list.next?.value ?? 0);
```

```text
3
2
```

## null or an error?

Return `T?` when "nothing" is a normal answer: a search that finds no match, a missing map key. [Throw](/Nickel/language/errors/) when something went wrong and the caller should not carry on as if it had not.
