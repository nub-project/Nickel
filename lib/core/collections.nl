struct Entry<K, V>
{
    public K key;
    public V value;
}

// A slot is one inserted pair, in insertion order. Its next is the following slot of the same bucket, -1 at the end of
// the chain, or -2 once the pair is removed. Removed slots stay until a rebuild, so that no other slot moves.
class Map<K extends Hashable<K>, V>
{
    private K[] slotKeys;
    private V[] slotValues;
    private int[] next;
    private int[] buckets;
    private int removed;

    public constructor()
    {
        this.clear();
    }

    public func put(K key, V value) -> void
    {
        int i = this.find(key);
        if (i >= 0)
        {
            this.slotValues[i] = value;
            return;
        }
        if ((this.len() + 1) * 4 > this.buckets.len() * 3)
        {
            this.rebuild(this.buckets.len() * 2);
        }
        this.append(key, value);
    }

    public func get(K key) -> V?
    {
        int i = this.find(key);
        if (i < 0) { return null; }
        return this.slotValues[i];
    }

    public func has(K key) -> bool
    {
        return this.find(key) >= 0;
    }

    public func remove(K key) -> bool
    {
        int bucket = this.bucketOf(key);
        int previous = -1;
        int i = this.buckets[bucket];
        while (i >= 0 && !this.slotKeys[i].equals(key))
        {
            previous = i;
            i = this.next[i];
        }
        if (i < 0) { return false; }
        if (previous < 0) { this.buckets[bucket] = this.next[i]; }
        else { this.next[previous] = this.next[i]; }
        this.next[i] = -2;
        this.removed++;
        if (this.removed * 4 > this.buckets.len())
        {
            this.rebuild(this.buckets.len());
        }
        return true;
    }

    public func len() -> int
    {
        return this.next.len() - this.removed;
    }

    public func clear() -> void
    {
        this.slotKeys = [];
        this.slotValues = [];
        this.next = [];
        this.removed = 0;
        this.resetBuckets(8);
    }

    public func keys() -> K[]
    {
        K[] result = [];
        for (int i = 0; i < this.next.len(); i++)
        {
            if (this.next[i] != -2) { result.push(this.slotKeys[i]); }
        }
        return result;
    }

    public func values() -> V[]
    {
        V[] result = [];
        for (int i = 0; i < this.next.len(); i++)
        {
            if (this.next[i] != -2) { result.push(this.slotValues[i]); }
        }
        return result;
    }

    public func entries() -> Entry<K, V>[]
    {
        Entry<K, V>[] result = [];
        for (int i = 0; i < this.next.len(); i++)
        {
            if (this.next[i] != -2)
            {
                result.push(Entry<K, V> { key: this.slotKeys[i], value: this.slotValues[i] });
            }
        }
        return result;
    }

    // The bucket count is a power of two. A product carries bits only upwards, so the high half of the hash is folded
    // down first, or keys that differ only there (whole floats, multiples of 2^40) would share a few buckets.
    private func bucketOf(K key) -> int
    {
        int hash = key.hashCode();
        hash = hash ^ (hash >> 32);
        return (hash.wrappingMul(2685821657736338717) >> 32) & (this.buckets.len() - 1);
    }

    private func find(K key) -> int
    {
        int i = this.buckets[this.bucketOf(key)];
        while (i >= 0 && !this.slotKeys[i].equals(key))
        {
            i = this.next[i];
        }
        return i;
    }

    private func append(K key, V value) -> void
    {
        int bucket = this.bucketOf(key);
        this.slotKeys.push(key);
        this.slotValues.push(value);
        this.next.push(this.buckets[bucket]);
        this.buckets[bucket] = this.next.len() - 1;
    }

    private func resetBuckets(int count) -> void
    {
        this.buckets = [];
        for (int i = 0; i < count; i++) { this.buckets.push(-1); }
    }

    private func rebuild(int count) -> void
    {
        K[] oldKeys = this.slotKeys;
        V[] oldValues = this.slotValues;
        int[] oldNext = this.next;
        this.slotKeys = [];
        this.slotValues = [];
        this.next = [];
        this.removed = 0;
        this.resetBuckets(count);
        for (int i = 0; i < oldNext.len(); i++)
        {
            if (oldNext[i] != -2) { this.append(oldKeys[i], oldValues[i]); }
        }
    }
}

class Set<T extends Hashable<T>>
{
    private Map<T, bool> table;

    public constructor()
    {
        this.table = new Map<T, bool>();
    }

    public func add(T item) -> bool
    {
        if (this.table.has(item)) { return false; }
        this.table.put(item, true);
        return true;
    }

    public func has(T item) -> bool
    {
        return this.table.has(item);
    }

    public func remove(T item) -> bool
    {
        return this.table.remove(item);
    }

    public func len() -> int
    {
        return this.table.len();
    }

    public func clear() -> void
    {
        this.table.clear();
    }

    public func items() -> T[]
    {
        return this.table.keys();
    }
}
