class Deep<T>
{
    public Deep<Deep<T>>? inner;
}

Deep<int> d = Deep<int> { inner: null };
