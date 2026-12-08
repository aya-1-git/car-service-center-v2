#include "UI.h"
using namespace std;

void UI::waitForKey()
{
    cout << "PRESS ANY KEY TO MOVE TO NEXT STEP !" << endl;
    char ch = cin.get();               // reads ONE character
    if (ch != '\n')
        cin.ignore(10000, '\n');       // if you typed a letter, also throw away the Enter that came with it
                                       // (otherwise that Enter is read by the NEXT step and it skips one step)
}

void UI::printScreen(int t,
                     priQueue<Car*>& idle, EarlyPQ& early, LateQueue& late, CountQueue<Car*>& ready,
                     CountQueue<Bay*>& freeDiag, priQueue<Car*>& diag,
                     WaitingQueue& waitMB, WaitingQueue& waitEB, WaitingQueue& waitWB,
                     CountQueue<Bay*>& freeMB, CountQueue<Bay*>& freeEB, CountQueue<Bay*>& freeWB,
                     priQueue<Car*>& serv, CountStack<Car*>& cncl, CountStack<Car*>& fnsh)
{
    cout << "Current Timestep:" << t << endl;

    cout << "=============== IDLE Cars [CarID, VT, PT] ================" << endl;
    cout << idle.GetCount() << " cars: ";
    idle.print(0, 15);
    if (idle.GetCount() > 15) cout << " ..... and so on";
    cout << endl << endl;

    cout << "=============== ERLY & LATE & REDY Cars [CarID, VT, PT] ============" << endl;
    cout << early.GetCount() << " ERLY: ";  early.print(0);  cout << endl;
    cout << late.GetCount()  << " LATE: ";  late.print(0);   cout << endl;
    cout << ready.GetCount() << " REDY: ";  ready.print(0);  cout << endl << endl;

    cout << "--------------- Free Diagnosis Bays IDs ------------------------" << endl;
    cout << freeDiag.GetCount() << " Diag Bays: ";
    freeDiag.print(0, -1, ", ");
    cout << endl << endl;

    cout << "=============== DIAG Cars [CarID, Diag Bay ID] ==================" << endl;
    cout << diag.GetCount() << " Cars in Diag: ";
    diag.print(1);
    cout << endl << endl;

    cout << "=============== Cars waiting for Service [CarID, next Serv Time] ========" << endl;
    cout << waitMB.GetCount() << " MB cars waiting: ";  waitMB.print(2);  cout << endl;
    cout << waitEB.GetCount() << " EB cars waiting: ";  waitEB.print(2);  cout << endl;
    cout << waitWB.GetCount() << " WB cars waiting: ";  waitWB.print(2);  cout << endl << endl;

    cout << "--------------- Free Bays IDs -----------------------------------" << endl;
    cout << freeMB.GetCount() << " MB free: ";  freeMB.print(0, -1, ", ");  cout << endl;
    cout << freeEB.GetCount() << " EB free: ";  freeEB.print(0, -1, ", ");  cout << endl;
    cout << freeWB.GetCount() << " WB free (ID, remaining capacity): ";  freeWB.print(0, -1, ", ");  cout << endl << endl;

    cout << "=============== In-Service Cars [CarID, Bay ID] ==================" << endl;
    cout << serv.GetCount() << " Cars in Serv: ";
    serv.print(1);
    cout << endl << endl;

    cout << "=============== CNCL Cars [CarID, CancelTime] ==================" << endl;
    cout << cncl.GetCount() << " cancelled: ";
    cncl.print(3);
    cout << endl << endl;

    cout << "=============== FNSH Cars [CarID, FinishTime] ==================" << endl;
    cout << fnsh.GetCount() << " DONE: ";
    fnsh.print(3);
    cout << endl;
}

bool UI::readInteractiveMode()
{
    int choice = 0;
    while (choice != 1 && choice != 2)
    {
        cout << "Select the program mode:" << endl;
        cout << "  1 - Interactive mode" << endl;
        cout << "  2 - Silent mode" << endl;
        cout << "Your choice: ";
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            choice = 0;
        }
    }
    cin.ignore(10000, '\n');           // throw away the Enter after the number
    return choice == 1;
}

void UI::readFileName(const char* prompt, char* name, int size)
{
    cout << prompt;
    cin.width(size);                    // never write more than size-1 characters
    cin >> name;
    cin.ignore(10000, '\n');           // throw away the Enter after the name
}

void UI::printMessage(const char* msg)
{
    cout << msg << endl;
}

void UI::printBonusScreen(VipQueue& vipReady, VipQueue& vipMB, VipQueue& vipEB, VipQueue& vipWB,
                          CountQueue<Car*>& combo, CountQueue<Car*>& rmot,
                          CountQueue<Bay*>& freeRB, priQueue<Car*>& resc)
{
    cout << endl << "=============== BONUS: VIP cars (highest priority first) [CarID, Level] ===============" << endl;
    cout << vipReady.GetCount() << " VIP REDY: ";  vipReady.print(5);  cout << endl;
    cout << "VIP waiting for service [CarID, next Serv Time]:" << endl;
    cout << vipMB.GetCount() << " VIP MB: ";  vipMB.print(2);  cout << endl;
    cout << vipEB.GetCount() << " VIP EB: ";  vipEB.print(2);  cout << endl;
    cout << vipWB.GetCount() << " VIP WB: ";  vipWB.print(2);  cout << endl;

    cout << endl << "=============== BONUS: COMBO cars waiting for MB + EB together [CarID, Combo Time] ===============" << endl;
    cout << combo.GetCount() << " COMBO waiting: ";  combo.print(6);  cout << endl;

    cout << endl << "=============== BONUS: REMOTE cars waiting for a rescue bay [CarID, Distance] ===============" << endl;
    cout << rmot.GetCount() << " RMOT: ";  rmot.print(4);  cout << endl;

    cout << endl << "--------------- Free Rescue Bays IDs ---------------" << endl;
    cout << freeRB.GetCount() << " RB free: ";  freeRB.print(0, -1, ", ");  cout << endl;

    cout << endl << "=============== BONUS: Cars being rescued [CarID, Rescue Bay ID] ===============" << endl;
    cout << resc.GetCount() << " Cars being rescued: ";  resc.print(1);  cout << endl;
}
