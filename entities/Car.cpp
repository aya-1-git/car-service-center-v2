#include "Car.h"
#include "Bay.h"

Car::Car(int cid, int pt, int vt, int dd)
{
    this->cid = cid;
    this->pt = pt;
    this->vt = vt;
    this->dd = dd;
    status = IDLE;
    seqType = SS;
    diagStart = diagEnd = 0;
    servStart = servEnd = 0;
    currentBay = nullptr;
    tw = ts = 0;
    ft = 0;
    lateTarget = 0;
    rescheduled = false;
    carType = NORMAL;
    vipLevel = 0;
    vipPriority = 0;
    comboDuration = 0;
    comboBay2 = nullptr;
    distanceKm = 0;
    dispatchTime = 0;
    rescueEnd = 0;
}

Car::~Car()
{
    Service* s;
    while (serviceList.dequeue(s))
        delete s;
}

int Car::getCID() const { return cid; }
int Car::getPT() const { return pt; }
int Car::getVT() const { return vt; }
int Car::getDD() const { return dd; }
CarStatus Car::getStatus() const { return status; }
SeqType Car::getSeqType() const { return seqType; }
CountQueue<Service*>& Car::getServiceList() { return serviceList; }
int Car::getDiagStart() const { return diagStart; }
int Car::getDiagEnd() const { return diagEnd; }
int Car::getServStart() const { return servStart; }
int Car::getServEnd() const { return servEnd; }
Bay* Car::getCurrentBay() const { return currentBay; }
int Car::getTW() const { return tw; }
int Car::getTS() const { return ts; }
int Car::getFT() const { return ft; }

void Car::setStatus(CarStatus s) { status = s; }
void Car::setSeqType(SeqType s) { seqType = s; }
void Car::setDiagStart(int t) { diagStart = t; }
void Car::setDiagEnd(int t) { diagEnd = t; }
void Car::setServStart(int t) { servStart = t; }
void Car::setServEnd(int t) { servEnd = t; }
void Car::setCurrentBay(Bay* b) { currentBay = b; }
void Car::setTW(int t) { tw = t; }
void Car::setTS(int t) { ts = t; }
void Car::setFT(int t) { ft = t; }
void Car::setPT(int t) { pt = t; }
void Car::setVT(int t) { vt = t; }
int Car::getLateTarget() const { return lateTarget; }
void Car::setLateTarget(int n) { lateTarget = n; }
bool Car::isRescheduled() const { return rescheduled; }
void Car::setRescheduled(bool r) { rescheduled = r; }

CarType Car::getCarType() const { return carType; }
void Car::setCarType(CarType t) { carType = t; }
int Car::getVipLevel() const { return vipLevel; }
void Car::setVipLevel(int l) { vipLevel = l; }
int Car::getVipPriority() const { return vipPriority; }
void Car::setVipPriority(int p) { vipPriority = p; }
int Car::getComboDuration() const { return comboDuration; }
void Car::setComboDuration(int d) { comboDuration = d; }
Bay* Car::getComboBay2() const { return comboBay2; }
void Car::setComboBay2(Bay* b) { comboBay2 = b; }
int Car::getDistanceKm() const { return distanceKm; }
void Car::setDistanceKm(int d) { distanceKm = d; }
int Car::getDispatchTime() const { return dispatchTime; }
void Car::setDispatchTime(int t) { dispatchTime = t; }
int Car::getRescueEnd() const { return rescueEnd; }
void Car::setRescueEnd(int t) { rescueEnd = t; }

void Car::print(std::ostream& os) const
{
    os << "[C" << cid << ", " << vt << ", " << pt << "]";
}

static void printBayLabel(std::ostream& os, Bay* bay)
{
    UnitType u = bay->getUnitType();
    char letter = (u == DU) ? 'D' : (u == MU) ? 'M' : (u == EU) ? 'E' : (u == WU) ? 'W' : 'R';
    os << letter;
    if (u != DU) os << 'B';          // service bays print MB9, EB5, WB3, RB1 (project example); diagnosis bays print D9
    os << bay->getID();
}

void Car::printWithBay(std::ostream& os) const
{
    os << "[C" << cid << ", ";
    if (currentBay)
    {
        printBayLabel(os, currentBay);
        if (comboBay2)
        {
            os << '+';
            printBayLabel(os, comboBay2);    // combo car: both bays, e.g. MB3+EB2
        }
    }
    else os << "-";
    os << "]";
}

void Car::printWithNextService(std::ostream& os)
{
    Service* s = nullptr;
    int d = 0;
    if (serviceList.peek(s) && s)
        d = s->duration;
    os << "[C" << cid << ", " << d << "]";
}

void Car::printWithFinishTime(std::ostream& os) const
{
    os << "[C" << cid << ", " << ft << "]";
}

std::ostream& operator<<(std::ostream& os, Car* c)
{
    if (c) c->print(os);
    return os;
}

void printItem(std::ostream& os, Car* c, int mode)
{
    if (!c) return;
    if (mode == 1) c->printWithBay(os);
    else if (mode == 2) c->printWithNextService(os);
    else if (mode == 3) c->printWithFinishTime(os);
    else if (mode == 4) os << "[C" << c->getCID() << ", " << c->getDistanceKm() << "km]";       // remote car
    else if (mode == 5) os << "[C" << c->getCID() << ", L" << c->getVipLevel() << "]";          // VIP car
    else if (mode == 6) os << "[C" << c->getCID() << ", " << c->getComboDuration() << "]";      // combo car
    else c->print(os);
}
