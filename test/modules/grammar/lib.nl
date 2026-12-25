export func twice(int x) -> int
{
    return x * 2;
}

export abstract class Shape
{
    protected constructor() {}

    public abstract func area() -> int;
}

export final class Square extends Shape
{
    final int side;
    public static final int made = 1;
    public final static string kind = "square";
    static int count;

    public constructor(int side)
    {
        super();
        this.side = side;
    }

    public override final func area() -> int
    {
        return this.side * this.side;
    }
}

export class Base
{
}

export struct Pair<A, B>
{
    public A first;
    public final B second;
}

export interface Named<T>
{
    func name(T prefix) -> string;
    func touch() -> void;
}

export enum Color
{
    Red,
    Green,
}

export const int LIMIT = 0x10;
export const var MASK = 0b101;
export extern func abort();
export extern func fabs(float x) -> float;
