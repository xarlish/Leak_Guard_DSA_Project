// CircularQueue.h - Member 3 (M. Ismail Ahmed)
//
// Our own queue built on a fixed-size ARRAY used in a circle.
// Each user has one. It keeps the times of his/her recent sensitive document
// accesses (the "sliding window" for the burst check in Feature 6).
//
// "front" is the index of the oldest time, "rear" is the index of the newest.
// When an index reaches the end of the array it wraps around to 0, so the
// free space at the start of the array is reused.
//
// enqueue / dequeue / peek: O(1).
// If the queue is full, the oldest time is dropped to make room.

#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

const int QUEUE_CAPACITY = 16;

class CircularQueue
{
public:
    CircularQueue();

    bool isEmpty();
    bool isFull();
    int size();

    void enqueue(long long time);       // add the newest time
    long long dequeue();                 // remove and return the oldest time
    long long peek();                    // look at the oldest time
    void removeOlderThan(long long limit);  // drop all times older than "limit"

private:
    long long items[QUEUE_CAPACITY];
    int front;
    int rear;
    int count;
};

#endif
