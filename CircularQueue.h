#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

template <typename T>
class CircularQueue {
private:
    T* buffer;
    int capacity;
    int frontIdx;
    int rearIdx;
    int count;

public:
    CircularQueue(int maxCap = 64)
        : capacity(maxCap), frontIdx(0), rearIdx(0), count(0) {
        buffer = new T[capacity];
    }

    ~CircularQueue() {
        delete[] buffer;
    }

    bool enqueue(const T& val) {
        if (isFull()) return false;
        buffer[rearIdx] = val;
        rearIdx = (rearIdx + 1) % capacity;
        count++;
        return true;
    }

    bool dequeue(T& outVal) {
        if (isEmpty()) return false;
        outVal = buffer[frontIdx];
        frontIdx = (frontIdx + 1) % capacity;
        count--;
        return true;
    }

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    int size() const { return count; }

    void clear() {
        frontIdx = 0;
        rearIdx = 0;
        count = 0;
    }
};

#endif