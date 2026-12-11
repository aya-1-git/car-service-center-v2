#pragma once
#include "../entities/Car.h"
#include "../entities/Bay.h"
#include "../ui/UI.h"
#include "../ds/CountQueue.h"
#include "../ds/priQueue.h"
#include "../ds/CountStack.h"
#include "../ds/EarlyPQ.h"
#include "../ds/LateQueue.h"
#include "../ds/WaitingQueue.h"
#include "../ds/VipQueue.h"

// priQueue: HIGHEST priority comes out first, so for "min X" order pass -X.

class Center
{
private:
    int totalCars;
    int currentTimestep;
    UI  ui;

    // ---- Car lists (pointers only: share, move, don't copy) ----
    priQueue<Car*>    idleList;      // priority = -VT
    EarlyPQ           earlyList;     // min PT
    LateQueue         lateList;      // arrival order
    CountQueue<Car*>  readyList;     // FCFS
    priQueue<Car*>    diagList;      // priority = -diagEnd
    WaitingQueue      waitMB;        // FCFS + running total service time
    WaitingQueue      waitEB;
    WaitingQueue      waitWB;
    priQueue<Car*>    servList;      // priority = -servEnd
    CountStack<Car*>  cnclList;      // top = latest cancel time
    CountStack<Car*>  fnshList;      // top = latest finish time

    // ---- Bay lists (pointers only) ----
    CountQueue<Bay*>  freeDiagBays;  // FCFS
    CountQueue<Bay*>  freeMB;        // FCFS
    CountQueue<Bay*>  freeEB;        // FCFS
    CountQueue<Bay*>  freeWB;        // wash bays that still have room

    // ---- Phase 2: parameters read from the input file ----
    int nDU, nMU, nEU, nWU;          // number of bays in each unit
    int wbCap;                       // capacity of a wash bay
    int pCancel, pResc;              // cancel / reschedule probabilities (0..100)

    // ---- Phase 2: simulation bookkeeping ----
    int onTimeCounter;               // on-time cars that have entered REDY so far (a late car waits for 3 of them)
    int onTimeThisStep;              // on-time cars that entered REDY in the current timestep
    int rescheduledCars;             // number of different cars that rescheduled
    int busyDU, busyMU, busyEU;      // bays in use right now
    int busyWUSlots;                 // wash slots in use right now
    long utilDU, utilMU, utilEU, utilWU;   // sum over all timesteps of the busy counters (for Bay Utilization)
    int simTime;                     // last timestep of the simulation

    // ---- BONUS ----
    VipQueue          vipReady;      // VIP cars waiting for diagnosis (sorted by VIP priority)
    VipQueue          vipMB;         // VIP cars waiting for a mechanical / electrical / wash bay
    VipQueue          vipEB;
    VipQueue          vipWB;
    CountQueue<Car*>  comboWait;     // COMBO cars waiting for an MB and an EB at the same time (FCFS)
    CountQueue<Car*>  rmotList;      // REMOTE cars waiting for a rescue bay (FCFS)
    priQueue<Car*>    rescList;      // REMOTE cars being rescued, priority = -(timestep they are back in the center)
    CountQueue<Bay*>  freeRB;        // free rescue bays
    int nRB;                         // number of rescue bays (mobile RBs)
    int rbSpeed;                     // speed of a rescue bay in km per timestep
    bool bonusEnabled;               // true when the input file uses any bonus feature
    int busyRB;
    long utilRB;

public:
    // ---------- Center.cpp: constructor, destructor, allCarsDone, chance, randInt ----------
    Center();
    ~Center();
    bool allCarsDone() const;
    void runRandomSimulation();       // PHASE 1 (Center_Sim_M10.cpp): calls 2.1 to 2.11 in order, every timestep

    // ---------- Phase 1 steps ----------
    void setupBays(int nDU, int nMU, int nEU, int nWU, int wbCap);
    void loadRandomCars(int count);
    void moveIdleToLists(int t);      // 2.1  (M1)
    void moveEarlyToReady(int t);     // 2.2  (M1)
    void cancelRandomLate(int t);     // 2.3  (M2)
    void moveLateToReady(int t);      // 2.4  (M2)
    void assignReadyToDiag(int t);    // 2.5   (M5)
    void finishDiagnosis(int t);      // 2.6, 2.7 (M6)
    void printState(int t);           // 2.11 (M9, forwards to ui.printScreen)
    void assignWaitToBays(int t);     // 2.8   (M7)
    void finishServices(int t);       // 2.9, 2.10 (M8)

    // ---------- PHASE 2 ----------
    void runPhase2();                              // Center_P2_Run.cpp: asks mode + file names, loads, simulates, writes
    bool loadInputFile(const char* fileName);      // Center_P2_Load.cpp
    bool runSimulation(bool interactive);          // Center_P2_Run.cpp: the real simulation
    bool writeOutputFile(const char* fileName);    // Center_P2_Output.cpp: car lines + statistics

    void arriveFromIdle(int t);                    // Center_P2_Arrivals.cpp
    void releaseEarlyToReady(int t);
    void cancelRandomLateP2(int t);
    void rescheduleEarly(int t);
    void earlyBoost(int t);
    void moveLateToReadyP2(int t);

    void finishServicesP2(int t);                  // Center_P2_Service.cpp
    void finishDiagnosisP2(int t);
    void assignReadyToDiagP2(int t);
    void assignWaitToBaysP2(int t);

    // ---------- BONUS (Center_P2_Bonus.cpp) ----------
    void dispatchRescue(int t);                    // a free rescue bay leaves to rescue the first RMOT car
    void finishRescue(int t);                      // rescued cars are back in the center -> REDY
    void printBonusState(int t);                   // extra screen: VIP / COMBO / RMOT / rescue lists

    // ---------- Read-only counters (tests / statistics) ----------
    int vipReadyCount() const    { return vipReady.GetCount(); }
    int comboWaitCount() const   { return comboWait.GetCount(); }
    int rmotCount() const        { return rmotList.GetCount(); }
    int rescCount() const        { return rescList.GetCount(); }
    int freeRBCount() const      { return freeRB.GetCount(); }
    int vipWaitCount() const     { return vipMB.GetCount() + vipEB.GetCount() + vipWB.GetCount(); }
    bool isBonusEnabled() const  { return bonusEnabled; }
    int idleCount() const        { return idleList.GetCount(); }
    int earlyCount() const       { return earlyList.GetCount(); }
    int lateCount() const        { return lateList.GetCount(); }
    int readyCount() const       { return readyList.GetCount(); }
    int diagCount() const        { return diagList.GetCount(); }
    int waitMBCount() const      { return waitMB.GetCount(); }
    int waitEBCount() const      { return waitEB.GetCount(); }
    int waitWBCount() const      { return waitWB.GetCount(); }
    int servCount() const        { return servList.GetCount(); }
    int cnclCount() const        { return cnclList.GetCount(); }
    int fnshCount() const        { return fnshList.GetCount(); }
    int freeDiagBayCount() const { return freeDiagBays.GetCount(); }
    int freeMBCount() const      { return freeMB.GetCount(); }
    int freeEBCount() const      { return freeEB.GetCount(); }
    int freeWBCount() const      { return freeWB.GetCount(); }

    // ---------- Shared helpers: chance/randInt in Center.cpp, the others in Center_Helpers.cpp ----------
    bool chance(int percent);                  // true with probability percent/100
    int  randInt(int lo, int hi);              // random int in [lo, hi]
    void assignRandomServices(Car* c);         // fills serviceList + seqType
    void moveToWaitList(Car* c);               // puts car in the WAIT list of its next service
    WaitingQueue& getWaitList(UnitType type);  // MU->waitMB, EU->waitEB, WU->waitWB
    VipQueue& getVipWaitList(UnitType type);   // VIP list of a unit
    Bay* takeServiceBay(int k);                // k: 0 = MB, 1 = EB, 2 = WB. Takes a slot of the first free bay (counts it busy)
    void releaseServiceBay(Bay* b);            // gives the slot back and puts the bay in its free list
    void beginService(Car* c, Bay* b, int duration, int t);   // car starts a service in bay b
    void cancelCar(Car* c, int t);             // status CNCL, finish time = cancel time, TW computed, push to cnclList
    void finishCar(Car* c, int t);             // status FNSH, finish time, TW computed, push to fnshList
};
