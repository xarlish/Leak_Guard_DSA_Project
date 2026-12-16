// CircularQueue.cpp - Member 3 (M. Ismail Ahmed)

#include "CircularQueue.h"

CircularQueue::CircularQueue()
{
    front = 0;
    rear = -1;
    count = 0;
}

bool CircularQueue::isEmpty()
{
    return count == 0;
}

bool CircularQueue::isFull()
{
    return count == QUEUE_CAPACITY;
}

int CircularQueue::size()
{
    return count;
}

void CircularQueue::enqueue(long long time)
{
    if (isFull())
    {
        dequeue();   // no room: drop the oldest time
    }
    rear = (rear + 1) % QUEUE_CAPACITY;   // move forward, wrapping to 0 at the end
    items[rear] = time;
    count++;
}

long long CircularQueue::dequeue()
{
    if (isEmpty())
    {
        return -1;
    }
    long long oldest = items[front];
    front = (front + 1) % QUEUE_CAPACITY;
    count--;
    return oldest;
}

long long CircularQueue::peek()
{
    if (isEmpty())
    {
        return -1;
    }
    return items[front];
}

void CircularQueue::removeOlderThan(long long limit)
{
    while (!isEmpty() && peek() < limit)
    {
        dequeue();
    }
}
