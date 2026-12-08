#pragma once
#include <iostream>
#include "../ds/CountQueue.h"

class Bay;   // forward declaration (Bay.h includes this file for UnitType)

enum CarStatus { IDLE, ERLY, LATE, REDY, DIAG, WAIT, SERV, CNCL, FNSH, RMOT, RESC };   // RMOT/RESC: bonus (remote car waiting / being rescued)
enum SeqType   { SS, FS };
enum UnitType  { DU, MU, EU, WU, RU };                                          // RU: bonus (rescue bay)
enum CarType   { NORMAL, VIP, COMBO, REMOTE };                                      // bonus car kinds
struct Service { UnitType type; int duration; };

class Car
{
private:
    int cid;                 // car ID (printed as C<cid>)
    int pt;                  // appointment time
    int vt;                  // arrival time
    int dd;                  // diagnosis duration
    CarStatus status;
    SeqType seqType;
    CountQueue<Service*> serviceList;   // required services; FRONT = current/next service
    int diagStart, diagEnd;
    int servStart, servEnd;
    Bay* currentBay;         // bay the car is in (nullptr if none)
    int tw, ts;              // total waiting / service time
    int ft;                  // finish time or cancel time
    int lateTarget;          // Phase 2: a late car may leave LATE once this many on-time cars have entered REDY
    bool rescheduled;        // Phase 2: true if this car rescheduled its appointment
    // ---- bonus ----
    CarType carType;         // NORMAL / VIP / COMBO / REMOTE
    int vipLevel;            // VIP: level 1..3 (from the input file)
    int vipPriority;         // VIP: bigger = served first (level first, then earlier arrival)
    int comboDuration;       // COMBO: length of the single combo service
    Bay* comboBay2;          // COMBO: the second bay (EB) held together with currentBay (MB)
    int distanceKm;          // REMOTE: distance of the car from the center
    int dispatchTime;        // REMOTE: timestep when a rescue bay left to rescue the car
    int rescueEnd;           // REMOTE: timestep when the car is back in the center

public:
    Car(int cid, int pt, int vt, int dd);
    ~Car();                  // deletes any services still in serviceList

    // ---- getters ----
    int getCID() const;
    int getPT() const;
    int getVT() const;
    int getDD() const;
    CarStatus getStatus() const;
    SeqType getSeqType() const;
    CountQueue<Service*>& getServiceList();
    int getDiagStart() const;
    int getDiagEnd() const;
    int getServStart() const;
    int getServEnd() const;
    Bay* getCurrentBay() const;
    int getTW() const;
    int getTS() const;
    int getFT() const;

    // ---- setters ----
    void setStatus(CarStatus s);
    void setSeqType(SeqType s);
    void setDiagStart(int t);
    void setDiagEnd(int t);
    void setServStart(int t);
    void setServEnd(int t);
    void setCurrentBay(Bay* b);
    void setTW(int t);
    void setTS(int t);
    void setFT(int t);
    void setPT(int t);
    void setVT(int t);
    int getLateTarget() const;
    void setLateTarget(int n);
    bool isRescheduled() const;
    void setRescheduled(bool r);

    // ---- bonus ----
    CarType getCarType() const;           void setCarType(CarType t);
    int getVipLevel() const;              void setVipLevel(int l);
    int getVipPriority() const;           void setVipPriority(int p);
    int getComboDuration() const;         void setComboDuration(int d);
    Bay* getComboBay2() const;            void setComboBay2(Bay* b);
    int getDistanceKm() const;            void setDistanceKm(int d);
    int getDispatchTime() const;          void setDispatchTime(int t);
    int getRescueEnd() const;             void setRescueEnd(int t);

    // ---- print helpers (none of them removes anything) ----
    void print(std::ostream& os = std::cout) const;                  // [C43, 90, 82]  = [CarID, VT, PT]
    void printWithBay(std::ostream& os = std::cout) const;           // [C1, D9]       = [CarID, Bay ID]
    void printWithNextService(std::ostream& os = std::cout);         // [C74, 9]       = [CarID, next service time]
    void printWithFinishTime(std::ostream& os = std::cout) const;    // [C99, 68]      = [CarID, finish/cancel time]
};

// the ONLY allowed friend-like operator (it only uses public getters, so no friendship is needed)
std::ostream& operator<<(std::ostream& os, Car* c);

// Used by every DS print(): mode 0 = [C, VT, PT], 1 = [C, bay], 2 = [C, next service time], 3 = [C, finish/cancel time],
//                           4 = [C, distance km], 5 = [C, VIP level], 6 = [C, combo time]
void printItem(std::ostream& os, Car* c, int mode);
