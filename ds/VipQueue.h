#pragma once
#include "priQueue.h"
#include "../entities/Car.h"

// Bonus: dedicated list for VIP cars. Sorted by the car's VIP priority (bigger first, equal priority = FIFO)
// and, like WaitingQueue, it keeps the running total of the NEXT-service durations of the cars inside.
class VipQueue : public priQueue<Car*>
{
private:
    int totalServiceTime;

    static int nextDuration(Car* c)
    {
        Service* s = nullptr;
        if (c->getServiceList().peek(s) && s)
            return s->duration;
        return 0;                                   // no service yet (VIP car in the VIP REDY list)
    }

public:
    VipQueue() : totalServiceTime(0) {}

    void enqueue(Car* const& c)
    {
        totalServiceTime += nextDuration(c);
        priQueue<Car*>::enqueue(c, c->getVipPriority());
    }

    bool dequeue(Car*& c)
    {
        int p;
        if (!priQueue<Car*>::dequeue(c, p))
            return false;
        totalServiceTime -= nextDuration(c);        // the service must still be at the front of the car's list here
        return true;
    }

    int GetTotalServiceTime() const { return totalServiceTime; }
};
