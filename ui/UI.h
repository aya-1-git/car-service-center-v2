#pragma once
#include <iostream>
#include "../entities/Car.h"
#include "../entities/Bay.h"
#include "../ds/CountQueue.h"
#include "../ds/priQueue.h"
#include "../ds/CountStack.h"
#include "../ds/EarlyPQ.h"
#include "../ds/LateQueue.h"
#include "../ds/WaitingQueue.h"
#include "../ds/VipQueue.h"

// Console input/output only. It never reads/writes the input/output files
// and it only calls each list's print().
class UI
{
public:
    void printScreen(int t,
                     priQueue<Car*>& idle, EarlyPQ& early, LateQueue& late, CountQueue<Car*>& ready,
                     CountQueue<Bay*>& freeDiag, priQueue<Car*>& diag,
                     WaitingQueue& waitMB, WaitingQueue& waitEB, WaitingQueue& waitWB,
                     CountQueue<Bay*>& freeMB, CountQueue<Bay*>& freeEB, CountQueue<Bay*>& freeWB,
                     priQueue<Car*>& serv, CountStack<Car*>& cncl, CountStack<Car*>& fnsh);

    // BONUS screen (VIP / COMBO / RMOT / rescue lists), printed after printScreen when a bonus feature is used
    void printBonusScreen(VipQueue& vipReady, VipQueue& vipMB, VipQueue& vipEB, VipQueue& vipWB,
                          CountQueue<Car*>& combo, CountQueue<Car*>& rmot,
                          CountQueue<Bay*>& freeRB, priQueue<Car*>& resc);

    void waitForKey();                                           // "PRESS ANY KEY TO MOVE TO NEXT STEP !"

    bool readInteractiveMode();                                  // asks the user; true = interactive, false = silent
    void readFileName(const char* prompt, char* name, int size); // asks for a file name (no spaces)
    void printMessage(const char* msg);                          // prints one line
};
