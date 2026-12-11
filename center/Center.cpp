#include "Center.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <set>
#include <vector>
using namespace std;

Center::Center()
{
    totalCars = 0;
    currentTimestep = 1;          // the simulation counter starts at 1
    nDU = nMU = nEU = nWU = 0;
    wbCap = 1;
    pCancel = pResc = 0;
    onTimeCounter = onTimeThisStep = 0;
    rescheduledCars = 0;
    busyDU = busyMU = busyEU = busyWUSlots = 0;
    utilDU = utilMU = utilEU = utilWU = 0;
    simTime = 0;
    nRB = 0;
    rbSpeed = 1;
    bonusEnabled = false;
    busyRB = 0;
    utilRB = 0;
    srand((unsigned)time(0));     // seed once, here (no globals)
}

Center::~Center()
{
    // Every car/bay is created once with new, so delete each pointer exactly once.
    std::vector<Car*> cars;          // every car, from every list
    std::set<Bay*>    bays;          // every bay, free or still held by a car
    Car* c;
    Bay* b;
    int   p;

    // 1) Take every car out of its list. Do not delete it yet: it knows its bay.
    while (idleList.dequeue(c, p))  cars.push_back(c);
    while (earlyList.dequeue(c, p)) cars.push_back(c);
    while (lateList.dequeue(c))     cars.push_back(c);
    while (readyList.dequeue(c))    cars.push_back(c);
    while (diagList.dequeue(c, p))  cars.push_back(c);
    while (waitMB.dequeue(c))       cars.push_back(c);
    while (waitEB.dequeue(c))       cars.push_back(c);
    while (waitWB.dequeue(c))       cars.push_back(c);
    while (servList.dequeue(c, p))  cars.push_back(c);
    while (cnclList.pop(c))         cars.push_back(c);
    while (fnshList.pop(c))         cars.push_back(c);
    while (vipReady.dequeue(c))     cars.push_back(c);
    while (vipMB.dequeue(c))        cars.push_back(c);
    while (vipEB.dequeue(c))        cars.push_back(c);
    while (vipWB.dequeue(c))        cars.push_back(c);
    while (comboWait.dequeue(c))    cars.push_back(c);
    while (rmotList.dequeue(c))     cars.push_back(c);
    while (rescList.dequeue(c, p))  cars.push_back(c);

    // 2) The free bays.
    while (freeDiagBays.dequeue(b)) bays.insert(b);
    while (freeMB.dequeue(b))       bays.insert(b);
    while (freeEB.dequeue(b))       bays.insert(b);
    while (freeWB.dequeue(b))       bays.insert(b);
    while (freeRB.dequeue(b))       bays.insert(b);

    // 3) The bays that cars still hold (run stopped early).
    for (std::size_t i = 0; i < cars.size(); i++)
    {
        b = cars[i]->getCurrentBay();
        if (b != nullptr) bays.insert(b);
        b = cars[i]->getComboBay2();
        if (b != nullptr) bays.insert(b);
    }

    // 4) Delete the cars first, then the bays. The set deletes each bay once.
    for (std::size_t i = 0; i < cars.size(); i++) delete cars[i];

    std::set<Bay*>::iterator it;
    for (it = bays.begin(); it != bays.end(); ++it) delete* it;
}

 bool Center::allCarsDone() const
 {
         return totalCars > 0 && fnshList.GetCount() + cnclList.GetCount() >= totalCars;
     }

bool Center::chance(int percent)
{
    return (rand() % 100) < percent;
}

int Center::randInt(int lo, int hi)
{
    return lo + rand() % (hi - lo + 1);
}
