#include <iostream>
#include "center/Center.h"
#include "entities/CarGenerator.h"
using namespace std;

// ======================================================================================
//  Member 1 test program.  It only uses public functions (no friendship, no globals).
//  Every line starts with [PASS] or [FAIL].  Lines marked "expected" are for you to eyeball.
//  Set WHAT_TO_RUN in main(): 0 = these tests, 1 = Phase 1 random simulation, 2 = Phase 2.
// ======================================================================================

static void check(bool ok, const char* what, int& pass, int& fail)
{
    if (ok) { pass++; cout << "[PASS] " << what << endl; }
    else    { fail++; cout << "[FAIL] " << what << endl; }
}

static void header(const char* title)
{
    cout << "\n==================== " << title << " ====================" << endl;
}

// ---------------------------------------------------------------- Car
static void testCar(int& pass, int& fail)
{
    header("Car");
    Car* c = new Car(7, 10, 8, 3);                       // cid, pt, vt, dd

    check(c->getCID() == 7 && c->getPT() == 10 && c->getVT() == 8 && c->getDD() == 3,
          "constructor stores cid / pt / vt / dd", pass, fail);
    check(c->getStatus() == IDLE, "new car is IDLE", pass, fail);
    check(c->getSeqType() == SS, "new car is SS by default", pass, fail);
    check(c->getCurrentBay() == nullptr, "new car has no bay", pass, fail);
    check(c->getTW() == 0 && c->getTS() == 0 && c->getFT() == 0, "tw / ts / ft start at 0", pass, fail);
    check(c->getDiagStart() == 0 && c->getDiagEnd() == 0 && c->getServStart() == 0 && c->getServEnd() == 0,
          "diag/serv start+end start at 0", pass, fail);

    c->setStatus(DIAG); c->setSeqType(FS);
    c->setDiagStart(4); c->setDiagEnd(7); c->setServStart(9); c->setServEnd(12);
    c->setTW(5); c->setTS(6); c->setFT(25);
    check(c->getStatus() == DIAG && c->getSeqType() == FS, "setStatus / setSeqType", pass, fail);
    check(c->getDiagStart() == 4 && c->getDiagEnd() == 7 && c->getServStart() == 9 && c->getServEnd() == 12,
          "diag/serv setters", pass, fail);
    check(c->getTW() == 5 && c->getTS() == 6 && c->getFT() == 25, "tw / ts / ft setters", pass, fail);

    // service list
    check(c->getServiceList().GetCount() == 0, "service list starts empty", pass, fail);
    Service* s1 = new Service; s1->type = MU; s1->duration = 6;
    Service* s2 = new Service; s2->type = EU; s2->duration = 2;
    c->getServiceList().enqueue(s1);
    c->getServiceList().enqueue(s2);
    Service* front = nullptr;
    check(c->getServiceList().GetCount() == 2 && c->getServiceList().peek(front) && front == s1,
          "service list keeps FIFO order, front = first service", pass, fail);

    // print helpers
    cout << "print()              : "; c->print();                 cout << "      expected [C7, 8, 10]" << endl;
    cout << "operator<<           : " << c;                        cout << "      expected [C7, 8, 10]" << endl;
    cout << "printWithFinishTime(): "; c->printWithFinishTime();   cout << "      expected [C7, 25]" << endl;
    cout << "printWithNextService : "; c->printWithNextService();  cout << "      expected [C7, 6]" << endl;
    cout << "printWithBay (none)  : "; c->printWithBay();          cout << "      expected [C7, -]" << endl;

    Bay* d = new Bay(9, DU, 1);
    c->setCurrentBay(d);
    check(c->getCurrentBay() == d, "setCurrentBay / getCurrentBay", pass, fail);
    cout << "printWithBay (DU)    : "; c->printWithBay();          cout << "      expected [C7, D9]" << endl;
    Bay* m = new Bay(9, MU, 1);
    c->setCurrentBay(m);
    cout << "printWithBay (MU)    : "; c->printWithBay();          cout << "      expected [C7, MB9]" << endl;

    c->setCurrentBay(nullptr);
    delete d;
    delete m;
    delete c;                                             // also deletes the 2 services
}

// ---------------------------------------------------------------- Bay
static void testBay(int& pass, int& fail)
{
    header("Bay");

    Bay* b = new Bay(4, DU, 1);
    check(b->getID() == 4 && b->getUnitType() == DU && b->getCapacity() == 1 && b->getRemainingCapacity() == 1,
          "constructor stores id / type / capacity", pass, fail);
    check(b->isEmpty() && !b->isFull(), "new bay is empty and not full", pass, fail);
    check(b->addCar() && b->isFull() && !b->isEmpty() && b->getRemainingCapacity() == 0, "addCar fills a 1-car bay", pass, fail);
    check(!b->addCar(), "addCar on a full bay returns false", pass, fail);
    check(b->removeCar() && b->isEmpty() && b->getRemainingCapacity() == 1, "removeCar frees it", pass, fail);
    check(!b->removeCar(), "removeCar on an empty bay returns false", pass, fail);

    Bay* w = new Bay(3, WU, 3);
    check(w->getCapacity() == 3 && w->getRemainingCapacity() == 3, "wash bay starts with capacity 3", pass, fail);
    w->addCar(); w->addCar();
    check(w->getRemainingCapacity() == 1 && !w->isFull() && !w->isEmpty(), "wash bay after 2 cars: 1 slot left", pass, fail);
    w->addCar();
    check(w->isFull() && !w->addCar(), "wash bay full after 3 cars, 4th rejected", pass, fail);
    w->removeCar();
    check(w->getRemainingCapacity() == 1, "wash bay frees one slot", pass, fail);

    Bay* mb = new Bay(14, MU, 1);
    Bay* eb = new Bay(5, EU, 1);
    cout << "printID: "; b->printID(); cout << " "; mb->printID(); cout << " "; eb->printID(); cout << " "; w->printID();
    cout << "      expected D4 M14 E5 W3" << endl;
    cout << "print  : "; b->print(); cout << " "; mb->print(); cout << " "; eb->print(); cout << " "; w->print();
    cout << "      expected D4 M14 E5 W3(1)" << endl;
    cout << "operator<< : " << w << "      expected W3(1)" << endl;

    delete b; delete w; delete mb; delete eb;
}

// ---------------------------------------------------------------- CarGenerator
static void testGenerator(int& pass, int& fail)
{
    header("CarGenerator");
    CarGenerator gen;
    bool idsOk = true, vtOk = true, ptOk = true, ddOk = true, statusOk = true;
    int lastVT = 0, early = 0, late = 0, onTime = 0;

    for (int i = 1; i <= 500; i++)
    {
        Car* c = gen.next();
        if (c->getCID() != i) idsOk = false;
        if (c->getVT() < lastVT) vtOk = false;
        lastVT = c->getVT();
        if (c->getPT() < 1) ptOk = false;
        if (c->getDD() < 1 || c->getDD() > 5) ddOk = false;
        if (c->getStatus() != IDLE) statusOk = false;
        if (c->getVT() < c->getPT()) early++;
        else if (c->getVT() > c->getPT()) late++;
        else onTime++;
        delete c;
    }
    check(idsOk, "500 cars: IDs are 1, 2, 3, ... with no gaps", pass, fail);
    check(vtOk, "VT never decreases (file/IDLE list sorted by VT)", pass, fail);
    check(ptOk, "PT is always >= 1", pass, fail);
    check(ddOk, "DD is always between 1 and 5", pass, fail);
    check(statusOk, "every generated car is IDLE", pass, fail);
    check(early > 0 && late > 0 && onTime > 0, "mix of early, late and on-time cars", pass, fail);
    cout << "early=" << early << " late=" << late << " on-time=" << onTime << endl;
}

// ---------------------------------------------------------------- DS used by Member 1's code
static void testDataStructures(int& pass, int& fail)
{
    header("Data structures (as used by Member 1)");

    // priQueue as IDLE list: priority = -VT, ties keep generation (ID) order
    CarGenerator gen;
    priQueue<Car*> idle;
    for (int i = 0; i < 100; i++)
    {
        Car* c = gen.next();
        idle.enqueue(c, -c->getVT());
    }
    check(idle.GetCount() == 100, "priQueue GetCount after 100 enqueues", pass, fail);
    cout << "first 3 of IDLE: "; idle.print(0, 3); cout << "      (VT must go up from left to right)" << endl;
    check(idle.GetCount() == 100, "priQueue print() removes nothing", pass, fail);

    bool sorted = true;
    int lastVT = -1, lastCID = 0, n = 0;
    Car* c; int p;
    while (idle.dequeue(c, p))
    {
        if (c->getVT() < lastVT) sorted = false;
        if (c->getVT() == lastVT && c->getCID() < lastCID) sorted = false;
        lastVT = c->getVT(); lastCID = c->getCID();
        n++;
        delete c;
    }
    check(sorted && n == 100 && idle.GetCount() == 0, "priQueue dequeues by VT, ties by ID, count back to 0", pass, fail);

    // EarlyPQ: ordered by PT, removeAt
    EarlyPQ early;
    Car* e[6];
    int pts[6] = { 50, 20, 40, 10, 30, 60 };
    for (int i = 0; i < 6; i++) { e[i] = new Car(i + 1, pts[i], 1, 1); early.enqueue(e[i], -pts[i]); }
    // order by PT: C4(10) C2(20) C5(30) C3(40) C1(50) C6(60)
    Car* r = nullptr;
    check(early.peek(r, p) && r == e[3], "EarlyPQ top = smallest PT", pass, fail);
    check(early.removeAt(0, r) && r == e[3] && early.GetCount() == 5, "EarlyPQ removeAt(0)", pass, fail);
    check(early.removeAt(2, r) && r == e[2] && early.GetCount() == 4, "EarlyPQ removeAt(middle)", pass, fail);
    check(early.removeAt(3, r) && r == e[5] && early.GetCount() == 3, "EarlyPQ removeAt(last)", pass, fail);
    check(!early.removeAt(3, r) && !early.removeAt(-1, r) && early.GetCount() == 3, "EarlyPQ removeAt out of range -> false, nothing lost", pass, fail);
    early.dequeue(r, p); bool o1 = (r == e[1]);
    early.dequeue(r, p); bool o2 = (r == e[4]);
    early.dequeue(r, p); bool o3 = (r == e[0]);
    check(o1 && o2 && o3 && early.GetCount() == 0, "EarlyPQ order of the rest unchanged after removeAt", pass, fail);
    for (int i = 0; i < 6; i++) delete e[i];

    // LateQueue: FCFS, removeAt keeps the order of the rest
    LateQueue late;
    Car* l[5];
    for (int i = 0; i < 5; i++) { l[i] = new Car(i + 1, 1, 1, 1); late.enqueue(l[i]); }
    check(late.GetCount() == 5, "LateQueue GetCount", pass, fail);
    cout << "LateQueue print: "; late.print(0); cout << endl;
    check(late.GetCount() == 5, "LateQueue print() removes nothing", pass, fail);
    check(late.removeAt(2, r) && r == l[2] && late.GetCount() == 4, "LateQueue removeAt(middle)", pass, fail);
    check(!late.removeAt(4, r) && !late.removeAt(-1, r) && late.GetCount() == 4, "LateQueue removeAt out of range -> false", pass, fail);
    bool order = true;
    Car* expect[4] = { l[0], l[1], l[3], l[4] };
    for (int i = 0; i < 4; i++) { late.dequeue(r); if (r != expect[i]) order = false; }
    check(order && late.GetCount() == 0, "LateQueue FCFS order kept after removeAt", pass, fail);
    for (int i = 0; i < 5; i++) delete l[i];

    // WaitingQueue: running total of the NEXT service time
    WaitingQueue wq;
    Car* w1 = new Car(1, 1, 1, 1);
    Car* w2 = new Car(2, 1, 1, 1);
    Service* a = new Service; a->type = MU; a->duration = 7;
    Service* b = new Service; b->type = MU; b->duration = 5;
    w1->getServiceList().enqueue(a);
    w2->getServiceList().enqueue(b);
    wq.enqueue(w1); wq.enqueue(w2);
    check(wq.GetCount() == 2 && wq.GetTotalServiceTime() == 12, "WaitingQueue total service time = 7 + 5", pass, fail);
    cout << "WaitingQueue print (next service time): "; wq.print(2); cout << "      expected [C1, 7] [C2, 5]" << endl;
    wq.dequeue(r);
    check(r == w1 && wq.GetTotalServiceTime() == 5 && wq.GetCount() == 1, "WaitingQueue dequeue is FCFS and lowers the total", pass, fail);
    wq.dequeue(r);
    check(wq.GetTotalServiceTime() == 0 && wq.GetCount() == 0, "WaitingQueue total back to 0", pass, fail);
    delete w1; delete w2;

    // CountStack (cancel / finish lists): LIFO, no size limit
    CountStack<Car*> st;
    Car* s0 = new Car(1, 1, 1, 1);
    bool allPushed = true;
    for (int i = 0; i < 5000; i++) if (!st.push(s0)) allPushed = false;
    check(allPushed && st.GetCount() == 5000, "CountStack holds 5000 cars (no size limit)", pass, fail);
    while (st.pop(r)) {}
    check(st.GetCount() == 0 && st.isEmpty(), "CountStack empties", pass, fail);
    Car* t1 = new Car(11, 1, 1, 1); Car* t2 = new Car(12, 1, 1, 1);
    t1->setFT(5); t2->setFT(9);
    st.push(t1); st.push(t2);
    cout << "CountStack print (latest first): "; st.print(3); cout << "      expected [C12, 9] [C11, 5]" << endl;
    check(st.GetCount() == 2, "CountStack print() removes nothing", pass, fail);
    st.pop(r);
    check(r == t2, "CountStack pops the latest first", pass, fail);
    delete s0; delete t1; delete t2;
}

// ---------------------------------------------------------------- Center: setup + steps 2.1, 2.2
static int sum4(const Center& c) { return c.idleCount() + c.earlyCount() + c.lateCount() + c.readyCount(); }

static void testCenter(int& pass, int& fail)
{
    header("Center: setupBays, loadRandomCars, steps 2.1 and 2.2");

    // empty lists must not crash
    Center empty;
    empty.moveIdleToLists(1);
    empty.moveEarlyToReady(1);
    check(sum4(empty) == 0, "steps 2.1 / 2.2 on empty lists do nothing and do not crash", pass, fail);

    Center center;
    center.setupBays(3, 5, 4, 3, 3);                     // nDU, nMU, nEU, nWU, wash capacity
    check(center.freeDiagBayCount() == 3, "setupBays: 3 diagnosis bays free", pass, fail);
    check(center.freeMBCount() == 5, "setupBays: 5 mechanical bays free", pass, fail);
    check(center.freeEBCount() == 4, "setupBays: 4 electrical bays free", pass, fail);
    check(center.freeWBCount() == 3, "setupBays: 3 wash bays free", pass, fail);

    center.loadRandomCars(120);
    check(center.idleCount() == 120, "loadRandomCars(120): all 120 cars are in IDLE", pass, fail);
    check(center.earlyCount() == 0 && center.lateCount() == 0 && center.readyCount() == 0 && center.diagCount() == 0,
          "other car lists are still empty", pass, fail);

    cout << "\n---- screen after setup (timestep 0) ----" << endl;
    center.printState(0);

    // step 2.1 : top 50 of IDLE go to ERLY / LATE / REDY   (120 -> 70 -> 20 -> 0 -> 0)
    for (int t = 1; t <= 4; t++)
    {
        int idle0 = center.idleCount();
        int expectedMoved = (idle0 < 50) ? idle0 : 50;
        center.moveIdleToLists(t);
        int moved = idle0 - center.idleCount();
        cout << "t=" << t << ": moveIdleToLists moved " << moved << " cars (IDLE was " << idle0 << ")" << endl;
        check(moved == expectedMoved, "2.1 moves min(50, IDLE size) cars out of IDLE", pass, fail);
        check(sum4(center) == 120, "2.1 loses no car and copies none (IDLE+ERLY+LATE+REDY == 120)", pass, fail);

        // step 2.2 : top 6 of ERLY go to REDY
        int early0 = center.earlyCount(), ready0 = center.readyCount();
        int expectedE = (early0 < 6) ? early0 : 6;
        center.moveEarlyToReady(t);
        check(early0 - center.earlyCount() == expectedE && center.readyCount() - ready0 == expectedE,
              "2.2 moves min(6, ERLY size) cars from ERLY to REDY", pass, fail);
        check(sum4(center) == 120, "2.2 loses no car (sum still 120)", pass, fail);

        if (t == 1)
        {
            cout << "\n---- screen after timestep 1 ----" << endl;
            center.printState(1);
        }
    }

    cout << "\nafter 4 steps: IDLE=" << center.idleCount() << " ERLY=" << center.earlyCount()
         << " LATE=" << center.lateCount() << " REDY=" << center.readyCount() << endl;
    check(center.idleCount() == 0, "IDLE is empty after 3 batches of up to 50 (120 cars)", pass, fail);
    check(center.earlyCount() + center.lateCount() + center.readyCount() == 120, "all 120 cars are in ERLY / LATE / REDY", pass, fail);
    check(center.earlyCount() > 0 && center.lateCount() > 0 && center.readyCount() > 0,
          "cars were spread over ERLY, LATE and REDY", pass, fail);

    // drain ERLY completely with step 2.2
    bool drained = true;
    int guard = 0;
    while (center.earlyCount() > 0 && guard++ < 1000)
    {
        int e0 = center.earlyCount();
        center.moveEarlyToReady(10);
        int expect = (e0 < 6) ? e0 : 6;
        if (e0 - center.earlyCount() != expect) drained = false;
    }
    check(drained && center.earlyCount() == 0, "2.2 drains ERLY 6 cars at a time", pass, fail);
    check(sum4(center) == 120, "still 120 cars in total", pass, fail);

    cout << "\n---- screen after ERLY was drained ----" << endl;
    center.printState(11);
}

int main()
{
    // 0 = Member 1 tests,  1 = Phase 1 random simulation,  2 = PHASE 2 (real simulation with input/output files)
    const int WHAT_TO_RUN = 2;

    if (WHAT_TO_RUN == 0)
    {
        int pass = 0, fail = 0;
        testCar(pass, fail);
        testBay(pass, fail);
        testGenerator(pass, fail);
        testDataStructures(pass, fail);
        testCenter(pass, fail);

        cout << "\n==================== RESULT ====================" << endl;
        cout << pass << " passed, " << fail << " failed" << endl;
        if (fail == 0) cout << "ALL MEMBER 1 TESTS PASSED" << endl;
        else           cout << "SOMETHING FAILED - look for the [FAIL] lines above" << endl;
        return fail == 0 ? 0 : 1;
    }

    if (WHAT_TO_RUN == 1)
    {
        Center center;
        center.runRandomSimulation();

        // final check from the team guide: everything is in FNSH or CNCL and every other list is empty
        int done = center.fnshCount() + center.cnclCount();
        bool othersEmpty = center.idleCount() == 0 && center.earlyCount() == 0 && center.lateCount() == 0 &&
                           center.readyCount() == 0 && center.diagCount() == 0 && center.servCount() == 0 &&
                           center.waitMBCount() == 0 && center.waitEBCount() == 0 && center.waitWBCount() == 0;
        cout << "Finished: " << center.fnshCount() << "  Cancelled: " << center.cnclCount()
             << "  Total: " << done << endl;
        cout << ((done == 1000 && othersEmpty) ? "FINAL CHECK PASSED" : "FINAL CHECK FAILED") << endl;
        return 0;
    }

    // Phase 2: asks for the mode (interactive / silent) and the file names, then runs the simulation
    Center center;
    center.runPhase2();
    return 0;
}
