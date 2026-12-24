import { exit } from "std/os";

test "before" {}

test "leaves the program" {
    exit(0);
}

test "never runs" {}
