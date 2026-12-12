#pragma once
#include <cstdlib>
#include <ctime>
#include <cstdint>

enum SlotState { EMPTY, OCCUPIED, DELETED };
enum ProbeMode { LINEAR, QUADRATIC };

template <typename V>
struct HashEntry {
    int key;
    V value;
    SlotState state;

    HashEntry() : key(0), value(), state(EMPTY) {}
};

template <typename V>
class HashTable {
private:
    int m;              // Table size (prime)
    long long p;        // Large prime > max key
    long long a, b;     // Universal hash parameters: a in [1, p-1], b in [0, p-1]
    ProbeMode mode;
    HashEntry<V>* table;
    int count;

    int universalHash(int key) const {
        long long k = static_cast<long long>(static_cast<uint32_t>(key));
        long long raw = (a * k + b) % p;
        if (raw < 0) raw += p;
        return static_cast<int>(raw % m);
    }

    int probeIndex(int key, int i) const {
        int base = universalHash(key);
        if (mode == LINEAR) {
            return (base + i) % m;
        } else {
            return static_cast<int>((base + 1LL * i * i) % m);
        }
    }

public:
    HashTable(int size = 101, long long primeP = 2147483647LL, ProbeMode probeMode = QUADRATIC) {
        mode = probeMode;
        m = size;
        p = primeP;
        count = 0;
        table = new HashEntry<V>[m];

        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned int>(std::time(nullptr)));
            seeded = true;
        }

        long long r1 = (static_cast<long long>(std::rand()) << 15) ^ std::rand();
        long long r2 = (static_cast<long long>(std::rand()) << 15) ^ std::rand();
        a = 1 + (r1 % (p - 1));
        b = r2 % p;
    }

    ~HashTable() {
        delete[] table;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(int key, const V& value) {
        int firstDeleted = -1;

        for (int i = 0; i < m; i++) {
            int probe = probeIndex(key, i);

            if (table[probe].state == OCCUPIED && table[probe].key == key) {
                table[probe].value = value; // update existing key
                return true;
            }
            if (table[probe].state == DELETED && firstDeleted == -1) {
                firstDeleted = probe;
            }
            if (table[probe].state == EMPTY) {
                int target = (firstDeleted != -1) ? firstDeleted : probe;
                table[target].key = key;
                table[target].value = value;
                table[target].state = OCCUPIED;
                count++;
                return true;
            }
        }

        if (firstDeleted != -1) {
            table[firstDeleted].key = key;
            table[firstDeleted].value = value;
            table[firstDeleted].state = OCCUPIED;
            count++;
            return true;
        }
        return false;
    }

    bool search(int key, V& outValue) const {
        for (int i = 0; i < m; i++) {
            int probe = probeIndex(key, i);
            if (table[probe].state == EMPTY) return false;
            if (table[probe].state == OCCUPIED && table[probe].key == key) {
                outValue = table[probe].value;
                return true;
            }
        }
        return false;
    }

    bool contains(int key) const {
        V dummy;
        return search(key, dummy);
    }

    bool remove(int key) {
        for (int i = 0; i < m; i++) {
            int probe = probeIndex(key, i);
            if (table[probe].state == EMPTY) return false;
            if (table[probe].state == OCCUPIED && table[probe].key == key) {
                table[probe].state = DELETED;
                count--;
                return true;
            }
        }
        return false;
    }

    int size() const { return count; }
    int capacity() const { return m; }
};