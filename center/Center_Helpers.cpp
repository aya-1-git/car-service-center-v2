#include "Center.h"
#include <climits>

// Shared helpers used by the simulation steps (2.7, 2.10).

WaitingQueue& Center::getWaitList(UnitType type)
{
    if (type == EU) return waitEB;
    if (type == WU) return waitWB;
    return waitMB;                       // MU (DU never has a waiting list)
}

// Diagnosis result: 1 to 3 random services (MU / EU / WU) + random SS/FS.
void Center::assignRandomServices(Car* c)
{
    int n = randInt(1, 3);
    for (int i = 0; i < n; i++)
    {
        Service* s = new Service;
        s->type = static_cast<UnitType>(randInt(MU, WU));
        s->duration = randInt(1, 5);
        c->getServiceList().enqueue(s);
    }
    c->setSeqType(chance(50) ? SS : FS);
}

// Puts the car in the WAIT list of its NEXT service (used by 2.10: "waiting for the next service").
// Convention: the FRONT of serviceList is the next service.
//  - SS: front service as is.
//  - FS: pick the service whose waiting list has the minimum total service time, bring it to the front.
void Center::moveToWaitList(Car* c)
{
    CountQueue<Service*>& sl = c->getServiceList();
    int n = sl.GetCount();
    if (n == 0)
        return;                          // nothing left (caller should send the car to FNSH)

    if (c->getSeqType() == FS && n > 1)
    {
        Service* s;
        int bestIdx = 0, bestTotal = INT_MAX;

        // pass 1: find the best service (queue order is unchanged after n dequeue/enqueue)
        for (int i = 0; i < n; i++)
        {
            sl.dequeue(s);
            int total = getWaitList(s->type).GetTotalServiceTime() + getVipWaitList(s->type).GetTotalServiceTime();
            if (total < bestTotal) { bestTotal = total; bestIdx = i; }
            sl.enqueue(s);
        }

        // pass 2: take the best one out, put it at the back, then rotate it to the front
        Service* chosen = nullptr;
        for (int i = 0; i < n; i++)
        {
            sl.dequeue(s);
            if (i == bestIdx) chosen = s;
            else sl.enqueue(s);
        }
        sl.enqueue(chosen);
        for (int i = 0; i < n - 1; i++)
        {
            sl.dequeue(s);
            sl.enqueue(s);
        }
    }

    Service* next;
    sl.peek(next);
    c->setStatus(WAIT);
    if (c->getCarType() == VIP)
        getVipWaitList(next->type).enqueue(c);   // BONUS: VIP cars wait in their own priority lists
    else
        getWaitList(next->type).enqueue(c);      // WaitingQueue adds next->duration to its running total
}

// ---------- Phase 2 helpers ----------
// FT = VT + TW + TS  =>  TW = FT - VT - TS  (everything that is not time inside a service bay is waiting time)

void Center::cancelCar(Car* c, int t)
{
    if (c->getStatus() == CNCL || c->getStatus() == FNSH) return;   // NEW: never report a car twice
    c->setStatus(CNCL);
    c->setCurrentBay(nullptr);
    c->setFT(t);                         // finish time = cancel time
    c->setTW(t - c->getVT() - c->getTS());
    cnclList.push(c);
}

void Center::finishCar(Car* c, int t)
{
    c->setStatus(FNSH);
    c->setCurrentBay(nullptr);
    c->setFT(t);
    c->setTW(t - c->getVT() - c->getTS());
    fnshList.push(c);
}

// ---------- BONUS helpers ----------

VipQueue& Center::getVipWaitList(UnitType type)
{
    if (type == EU) return vipEB;
    if (type == WU) return vipWB;
    return vipMB;
}

// Takes a slot in a service bay of the unit k (0 = MB, 1 = EB, 2 = WB). The caller must have checked that one is free.
// A wash bay stays in the "bays with room" list until it is completely full.
Bay* Center::takeServiceBay(int k)
{
    Bay* b = nullptr;
    if (k == 2)
    {
        freeWB.peek(b);
        b->addCar();
        busyWUSlots++;
        if (b->isFull())
            freeWB.dequeue(b);
    }
    else if (k == 0)
    {
        freeMB.dequeue(b);
        b->addCar();
        busyMU++;
    }
    else
    {
        freeEB.dequeue(b);
        b->addCar();
        busyEU++;
    }
    return b;
}

// Gives a slot back. MB / EB go back to their free list; a wash bay re-enters its list only if it was full.
void Center::releaseServiceBay(Bay* b)
{
    if (!b) return;
    bool wasFull = b->isFull();
    if (!b->removeCar()) return;     // the bay is already empty: stop, do not count it twice
    if (b->getUnitType() == MU) { freeMB.enqueue(b); busyMU--; }
    else if (b->getUnitType() == EU) { freeEB.enqueue(b); busyEU--; }
    else if (b->getUnitType() == WU)
    {
        if (wasFull) freeWB.enqueue(b);
        busyWUSlots--;
    }
}

void Center::beginService(Car* c, Bay* b, int duration, int t)
{
    c->setCurrentBay(b);
    c->setStatus(SERV);
    c->setServStart(t);
    c->setServEnd(t + duration);
    servList.enqueue(c, -c->getServEnd());
}
