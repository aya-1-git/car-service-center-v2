#include "Center.h"

// ======================================================================================
//  Phase 2: everything that happens BEFORE diagnosis (IDLE, ERLY, LATE, REDY)
// ======================================================================================

// Cars whose arrival time VT has come leave IDLE:
//   VT < PT  -> ERLY (ordered by PT)      VT > PT  -> LATE (arrival order)      VT == PT -> REDY (on time)
void Center::arriveFromIdle(int t)
{
    Car* c;
    int p;
    while (idleList.peek(c, p) && c->getVT() <= t)
    {
        idleList.dequeue(c, p);

        // BONUS: VIP cars bypass ERLY / LATE and go straight to their own REDY list;
        //        REMOTE cars wait in RMOT for a rescue bay.
        if (c->getCarType() == VIP)
        {
            c->setStatus(REDY);
            vipReady.enqueue(c);
            continue;
        }
        if (c->getCarType() == REMOTE)
        {
            c->setStatus(RMOT);
            rmotList.enqueue(c);
            continue;
        }

        if (c->getVT() < c->getPT())
        {
            c->setStatus(ERLY);
            earlyList.enqueue(c, -c->getPT());
        }
        else if (c->getVT() > c->getPT())
        {
            c->setStatus(LATE);
            c->setLateTarget(onTimeCounter + 3);     // it must wait for 3 more on-time cars to enter REDY
            lateList.enqueue(c);
        }
        else
        {
            c->setStatus(REDY);
            readyList.enqueue(c);
            onTimeCounter++;
            onTimeThisStep++;
        }
    }
}

// Early cars may not enter REDY before their appointment time: when PT == current timestep they go to REDY.
void Center::releaseEarlyToReady(int t)
{
    Car* c;
    int p;
    while (earlyList.peek(c, p) && c->getPT() <= t)
    {
        earlyList.dequeue(c, p);
        c->setStatus(REDY);
        readyList.enqueue(c);
        onTimeCounter++;                             // it enters REDY at its appointment time = on time
        onTimeThisStep++;
    }
}

// A late car may decide to leave: with probability Pcancel a RANDOM car of LATE (not only the first) goes to CNCL.
void Center::cancelRandomLateP2(int t)
{
    int n = lateList.GetCount();
    if (n == 0 || !chance(pCancel))
        return;

    Car* c = nullptr;
    lateList.removeAt(randInt(0, n - 1), c);
    cancelCar(c, t);
}

// Early appointment rescheduling: with probability Presc a RANDOM early car gets a new PT (> old PT)
// and a new VT (> current timestep) and goes back to IDLE because it has not arrived yet.
void Center::rescheduleEarly(int t)
{
    int n = earlyList.GetCount();
    if (n == 0 || !chance(pResc))
        return;

    Car* c = nullptr;
    earlyList.removeAt(randInt(0, n - 1), c);

    c->setPT(c->getPT() + randInt(1, 10));
    c->setVT(t + randInt(1, 10));
    c->setStatus(IDLE);
    if (!c->isRescheduled())
    {
        c->setRescheduled(true);
        rescheduledCars++;
    }
    idleList.enqueue(c, -c->getVT());
}

// If REDY is empty AND no new on-time car arrived in this timestep, up to 3 cars from the top of ERLY go to REDY.
void Center::earlyBoost(int t)
{
    if (!readyList.isEmpty() || !vipReady.isEmpty() || onTimeThisStep > 0)
        return;

    Car* c;
    int p;
    for (int i = 0; i < 3; i++)
    {
        if (!earlyList.dequeue(c, p))
            break;
        c->setStatus(REDY);
        readyList.enqueue(c);                        // moved early: it does NOT count as an on-time car
    }
}

// A late car must wait for 3 on-time cars to enter REDY before it moves to REDY.
// At most 2 late cars move per timestep.
// Safety rule: if the rest of the system is completely empty no on-time car can ever come, so the late car
// is released anyway (otherwise the simulation would never end).
void Center::moveLateToReadyP2(int t)
{
    bool restIsEmpty = idleList.isEmpty() && earlyList.isEmpty() && readyList.isEmpty() &&
                       diagList.isEmpty() && servList.isEmpty() &&
                       waitMB.isEmpty() && waitEB.isEmpty() && waitWB.isEmpty() &&
                       vipReady.isEmpty() && vipMB.isEmpty() && vipEB.isEmpty() && vipWB.isEmpty() &&
                       comboWait.isEmpty() && rmotList.isEmpty() && rescList.isEmpty();

    Car* c;
    for (int i = 0; i < 2; i++)
    {
        if (!lateList.peek(c))
            break;
        if (c->getLateTarget() > onTimeCounter && !restIsEmpty)
            break;                                   // the top late car still has to wait (the others are behind it)

        lateList.dequeue(c);
        c->setStatus(REDY);
        readyList.enqueue(c);
    }
}
