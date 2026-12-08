#include "Center.h"
#include <fstream>
#include <cstdio>

// Reads the input file:
//   line 1:  N_DU N_MU N_EU N_WU        number of bays in each unit
//   line 2:  WB_Cap                      capacity of a wash bay
//   line 3:  Pcancel Presc               cancel / reschedule probabilities (0..100)
//   line 4:  M                           number of cars
//   then M lines:  VT CID PT DD          (sorted by VT)  -- one line per car
//
// BONUS (optional, the plain format above still works):
//   a car line may end with one extra word:
//        V <level>      VIP car, level 1..3 (3 = most important)
//        C <time>       COMBO car: needs one MB and one EB together for <time> timesteps (no service list)
//        R <km>         REMOTE car asking for help from <km> kilometres away (VT = PT = time of the request)
//   after the M car lines, one optional line:
//        RU <N_RB> <speed>     number of rescue bays and their speed in km per timestep
//
// Creates the bays, creates every car ONCE with new and puts it in the IDLE list.
// Returns false if the file cannot be opened or something in it is wrong.
bool Center::loadInputFile(const char* fileName)
{
    std::ifstream in(fileName);
    if (!in.is_open())
        return false;

    int m;
    if (!(in >> nDU >> nMU >> nEU >> nWU >> wbCap >> pCancel >> pResc >> m))
        return false;

    // every unit needs at least one bay, otherwise cars needing it would wait forever
    if (nDU < 1 || nMU < 1 || nEU < 1 || nWU < 1 || wbCap < 1)
        return false;
    if (pCancel < 0 || pCancel > 100 || pResc < 0 || pResc > 100 || m < 0)
        return false;

    setupBays(nDU, nMU, nEU, nWU, wbCap);

    char line[256];
    in.getline(line, sizeof(line));                  // rest of the "M" line

    int loaded = 0;
    int remoteCars = 0;
    while (loaded < m && in.getline(line, sizeof(line)))
    {
        int vt, cid, pt, dd, param = 0;
        char kind[16] = "";
        int n = std::sscanf(line, "%d %d %d %d %15s %d", &vt, &cid, &pt, &dd, kind, &param);
        if (n == EOF)
            continue;                                // blank line
        if (n < 4)
            return false;                            // damaged line

        Car* c = new Car(cid, pt, vt, dd);
        if (n >= 5)
        {
            char k = kind[0];
            if ((k == 'N' || k == 'n') && n == 5)
            {
                // explicitly a normal car
            }
            else if ((k == 'V' || k == 'v') && n == 6 && param >= 1 && param <= 3)
            {
                c->setCarType(VIP);
                c->setVipLevel(param);
                c->setVipPriority(param * 1000000 - vt);     // factor 1: VIP level, factor 2: earlier arrival first
                bonusEnabled = true;
            }
            else if ((k == 'C' || k == 'c') && n == 6 && param >= 1)
            {
                c->setCarType(COMBO);
                c->setComboDuration(param);
                bonusEnabled = true;
            }
            else if ((k == 'R' || k == 'r') && n == 6 && param >= 1)
            {
                c->setCarType(REMOTE);
                c->setDistanceKm(param);
                c->setPT(vt);                        // for a remote car VT = PT = time the request is received
                remoteCars++;
                bonusEnabled = true;
            }
            else
            {
                delete c;
                return false;                        // unknown word or missing number
            }
        }
        idleList.enqueue(c, -vt);                    // min VT first (equal VT keep the file order)
        loaded++;
    }
    totalCars = loaded;

    // optional rescue unit line
    while (in.getline(line, sizeof(line)))
    {
        int a, b;
        if (std::sscanf(line, " RU %d %d", &a, &b) == 2)
        {
            nRB = a;
            rbSpeed = b;
        }
    }
    if (remoteCars > 0 && (nRB < 1 || rbSpeed < 1))
        return false;                                // remote cars need rescue bays
    if (nRB < 0 || (nRB > 0 && rbSpeed < 1))
        return false;
    for (int i = 1; i <= nRB; i++)
        freeRB.enqueue(new Bay(i, RU, 1));
    if (nRB > 0)
        bonusEnabled = true;

    return true;
}
