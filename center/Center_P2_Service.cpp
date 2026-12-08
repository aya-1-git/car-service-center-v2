#include "Center.h"

// ======================================================================================
//  Phase 2: diagnosis and service bays   (+ BONUS: VIP lists first, COMBO cars)
// ======================================================================================

// Cars whose service ended leave their bay (the bay becomes free again).
// Last service -> FNSH, otherwise the car goes back to the WAIT list of its next service.
// A COMBO car frees BOTH its bays and has no service list, so it simply finishes.
void Center::finishServicesP2(int t)
{
    Car* c = nullptr;
    int p;
    while (servList.peek(c, p) && c->getServEnd() <= t)
    {
        servList.dequeue(c, p);

        releaseServiceBay(c->getCurrentBay());
        if (c->getComboBay2())
        {
            releaseServiceBay(c->getComboBay2());
            c->setComboBay2(nullptr);
        }
        c->setCurrentBay(nullptr);
        c->setTS(c->getTS() + (c->getServEnd() - c->getServStart()));

        Service* done = nullptr;                     // the finished service is the front of the car's list
        if (c->getServiceList().dequeue(done))
            delete done;

        if (c->getServiceList().isEmpty())
            finishCar(c, t);
        else
            moveToWaitList(c);
    }
}

// Cars whose diagnosis ended leave the diagnosis bay.
// With probability Pcancel the car cancels (it can't afford the services); VIP cars never cancel.
// Otherwise a COMBO car waits for an MB + EB pair, and every other car gets random services + SS/FS
// and goes to the WAIT list (VIP list for VIP cars) of its first service.
void Center::finishDiagnosisP2(int t)
{
    Car* c = nullptr;
    int p;
    while (diagList.peek(c, p) && c->getDiagEnd() <= t)
    {
        diagList.dequeue(c, p);

        Bay* b = c->getCurrentBay();
        if (b)
        {
            b->removeCar();
            freeDiagBays.enqueue(b);
            busyDU--;
        }
        c->setCurrentBay(nullptr);

        if (c->getCarType() != VIP && chance(pCancel))
        {
            cancelCar(c, t);
        }
        else if (c->getCarType() == COMBO)
        {
            c->setStatus(WAIT);
            comboWait.enqueue(c);
        }
        else
        {
            assignRandomServices(c);
            moveToWaitList(c);
        }
    }
}

// Every free diagnosis bay takes one car: VIP cars first (by VIP priority), then the normal REDY list (FCFS).
// Diagnosis lasts DD timesteps (from the file).
void Center::assignReadyToDiagP2(int t)
{
    Car* c;
    Bay* b;
    while (!freeDiagBays.isEmpty() && (!vipReady.isEmpty() || !readyList.isEmpty()))
    {
        freeDiagBays.dequeue(b);
        if (!vipReady.isEmpty())
            vipReady.dequeue(c);
        else
            readyList.dequeue(c);

        b->addCar();
        busyDU++;
        c->setCurrentBay(b);
        c->setStatus(DIAG);
        c->setDiagStart(t);
        c->setDiagEnd(t + c->getDD());
        diagList.enqueue(c, -c->getDiagEnd());
    }
}

// Free service bays take cars in this order:
//   1) VIP cars (their own lists, sorted by priority)
//   2) COMBO cars: they need one MB and one EB at the SAME timestep, both are taken together
//   3) normal cars, FCFS. While a COMBO car is waiting, free MB / EB bays are held for it
//      (otherwise normal cars would grab every bay the moment it frees and the combo car would wait forever).
void Center::assignWaitToBaysP2(int t)
{
    WaitingQueue*     waits[3] = { &waitMB, &waitEB, &waitWB };
    VipQueue*         vips[3]  = { &vipMB, &vipEB, &vipWB };
    CountQueue<Bay*>* frees[3] = { &freeMB, &freeEB, &freeWB };

    // 1) VIP
    for (int k = 0; k < 3; k++)
    {
        while (!vips[k]->isEmpty() && !frees[k]->isEmpty())
        {
            Car* c = nullptr;
            vips[k]->dequeue(c);                     // service still at the front: the list lowers its total correctly
            Service* s = nullptr;
            c->getServiceList().peek(s);
            beginService(c, takeServiceBay(k), s->duration, t);
        }
    }

    // 2) COMBO
    while (!comboWait.isEmpty() && !freeMB.isEmpty() && !freeEB.isEmpty())
    {
        Car* c = nullptr;
        comboWait.dequeue(c);
        Bay* mb = takeServiceBay(0);
        Bay* eb = takeServiceBay(1);
        c->setComboBay2(eb);
        beginService(c, mb, c->getComboDuration(), t);
    }

    // 3) normal cars
    bool holdMBandEB = !comboWait.isEmpty();
    for (int k = 0; k < 3; k++)
    {
        if (holdMBandEB && k < 2)
            continue;                                // MB / EB are reserved for the waiting combo car

        while (!waits[k]->isEmpty() && !frees[k]->isEmpty())
        {
            Car* c = nullptr;
            waits[k]->dequeue(c);
            Service* s = nullptr;
            c->getServiceList().peek(s);
            beginService(c, takeServiceBay(k), s->duration, t);
        }
    }
}
