#include "Center.h"

// ======================================================================================
//  BONUS: Mobile Service Van & Rescue Unit (RU)
//
//  A REMOTE car (input line "... R <km>") asks for help: VT = PT = the time of the request.
//  It waits in the RMOT list until a rescue bay (RB) is free. The RB drives to the car and tows it back:
//      trip time = 2 * ceil(distance / speed)      (speed = km per timestep, from the "RU" line)
//  During the trip the RB is busy. When it is back, the car enters REDY and follows the normal flow
//  (diagnosis, services). The whole time from the request until the car is in the center counts as waiting time.
// ======================================================================================

// Every free rescue bay leaves for the first car of RMOT (FCFS).
void Center::dispatchRescue(int t)
{
    while (!rmotList.isEmpty() && !freeRB.isEmpty())
    {
        Car* c = nullptr;
        Bay* rb = nullptr;
        rmotList.dequeue(c);
        freeRB.dequeue(rb);

        rb->addCar();
        busyRB++;

        int oneWay = (c->getDistanceKm() + rbSpeed - 1) / rbSpeed;      // ceil(distance / speed)
        if (oneWay < 1) oneWay = 1;

        c->setDispatchTime(t);
        c->setRescueEnd(t + 2 * oneWay);
        c->setCurrentBay(rb);
        c->setStatus(RESC);
        rescList.enqueue(c, -c->getRescueEnd());
    }
}

// Rescued cars that are back in the center go to REDY and their rescue bay is free again.
void Center::finishRescue(int t)
{
    Car* c = nullptr;
    int p;
    while (rescList.peek(c, p) && c->getRescueEnd() <= t)
    {
        rescList.dequeue(c, p);

        Bay* rb = c->getCurrentBay();
        if (rb)
        {
            rb->removeCar();
            freeRB.enqueue(rb);
            busyRB--;
        }
        c->setCurrentBay(nullptr);
        c->setStatus(REDY);
        readyList.enqueue(c);                        // not an "on-time" car for the late-car rule
    }
}

// Extra screen for the bonus lists (the UI only calls each list's print()).
void Center::printBonusState(int t)
{
    ui.printBonusScreen(vipReady, vipMB, vipEB, vipWB, comboWait, rmotList, freeRB, rescList);
}
