#include "Center.h"
#include <fstream>
#include <iomanip>
#include <cstdio>

// Writes the output file: one line per car sorted DESCENDING by finish timestep, then the statistics.
// cnclList and fnshList are stacks whose top is the latest time, so merging them gives the descending order.
// The cars are popped to write them and pushed back afterwards, so the lists end up unchanged.
// BONUS: when a bonus feature is used, every line gets a Type column (N normal, V VIP, C combo, R remote)
//        and a "Bonus Statistics" block is added at the end.
bool Center::writeOutputFile(const char* fileName)
{
    std::ofstream out(fileName);
    if (!out.is_open())
        return false;

    CountStack<Car*> keepF, keepC;                   // temporary stacks used to restore the two lists
    long sumTW = 0, sumTS = 0;                       // all cars
    long sumTWfs = 0, sumTWss = 0;                   // finished cars with a service list only
    int nFS = 0, nSS = 0, nCancelled = 0;

    // bonus accumulators
    int nVip = 0, nCombo = 0, nComboDone = 0, nRemote = 0, nNormal = 0;
    long twVip = 0, twCombo = 0, tsCombo = 0, twNormal = 0;
    long rmotWait = 0, rescueTrip = 0;

    out << std::left << std::setw(8) << "FT" << std::setw(9) << "CID" << std::setw(8) << "PT"
        << std::setw(8) << "VT" << std::setw(8) << "TW" << std::setw(8) << "TS" << "State";
    if (bonusEnabled)
        out << "   Type";
    out << "\n";

    Car* f = nullptr;
    Car* c = nullptr;
    bool hasF = fnshList.peek(f);
    bool hasC = cnclList.peek(c);
    while (hasF || hasC)
    {
        bool takeF = hasF && (!hasC || f->getFT() >= c->getFT());
        Car* cur = nullptr;
        if (takeF) { fnshList.pop(cur); keepF.push(cur); hasF = fnshList.peek(f); }
        else       { cnclList.pop(cur); keepC.push(cur); hasC = cnclList.peek(c); }

        char label[24];
        std::snprintf(label, sizeof(label), "C%d", cur->getCID());
        out << std::left << std::setw(8) << cur->getFT() << std::setw(9) << label << std::setw(8) << cur->getPT()
            << std::setw(8) << cur->getVT() << std::setw(8) << cur->getTW() << std::setw(8) << cur->getTS()
            << (takeF ? 'F' : 'C');
        if (bonusEnabled)
        {
            char type = 'N';
            if (cur->getCarType() == VIP) type = 'V';
            else if (cur->getCarType() == COMBO) type = 'C';
            else if (cur->getCarType() == REMOTE) type = 'R';
            out << "       " << type;
        }
        out << "\n";

        sumTW += cur->getTW();
        sumTS += cur->getTS();
        if (!takeF)
            nCancelled++;
        else if (cur->getCarType() != COMBO)
        {
            if (cur->getSeqType() == FS) { nFS++; sumTWfs += cur->getTW(); }
            else                         { nSS++; sumTWss += cur->getTW(); }
        }

        if (cur->getCarType() == VIP)        { nVip++;   twVip += cur->getTW(); }
        else if (cur->getCarType() == COMBO) { nCombo++; twCombo += cur->getTW(); if (takeF) { nComboDone++; tsCombo += cur->getTS(); } }
        else if (cur->getCarType() == REMOTE)
        {
            nRemote++;
            if (cur->getDispatchTime() > 0)
            {
                rmotWait += cur->getDispatchTime() - cur->getVT();
                rescueTrip += cur->getRescueEnd() - cur->getDispatchTime();
            }
        }
        if (cur->getCarType() == NORMAL)     { nNormal++; twNormal += cur->getTW(); }
    }

    // put the cars back (popping reversed the order, so pushing them back restores it)
    Car* cur = nullptr;
    while (keepF.pop(cur)) fnshList.push(cur);
    while (keepC.pop(cur)) cnclList.push(cur);

    // ---------------- statistics ----------------
    double total = (double)totalCars;
    double T = (double)simTime;
    double avgTW = (totalCars > 0) ? sumTW / total : 0.0;
    double avgTS = (totalCars > 0) ? sumTS / total : 0.0;

    double dbU = (nDU > 0 && T > 0) ? 100.0 * utilDU / (nDU * T) : 0.0;
    double mbU = (nMU > 0 && T > 0) ? 100.0 * utilMU / (nMU * T) : 0.0;
    double ebU = (nEU > 0 && T > 0) ? 100.0 * utilEU / (nEU * T) : 0.0;
    double wbU = (nWU > 0 && T > 0) ? 100.0 * utilWU / ((double)nWU * wbCap * T) : 0.0;

    out << "\n--------------------------  Statistics  --------------------------\n";
    out << "Total Simulation Time = " << simTime << " | Total Cars = " << totalCars << "\n";
    out << std::fixed << std::setprecision(1);
    out << "Avg Waiting Time (TW) = " << avgTW << " timesteps | Avg Service Time (TS) = " << avgTS << " timesteps\n";
    if (avgTS > 0)
        out << "Average Wait-to-Service Ratio: " << 100.0 * avgTW / avgTS << "% (Avg wait/Avg Service)\n";
    else
        out << "Average Wait-to-Service Ratio: N/A (no service time)\n";
    out << "Bay Utilization: MB = " << mbU << "%, WB = " << wbU << "%, EB = " << ebU << "%, DB = " << dbU << "%\n";
    out << "Cancellation Rate = " << ((totalCars > 0) ? 100.0 * nCancelled / total : 0.0) << "% | "
        << "Rescheduling Rate = " << ((totalCars > 0) ? 100.0 * rescheduledCars / total : 0.0) << "%\n";

    if (nFS > 0 && nSS > 0)
    {
        double avgFS = (double)sumTWfs / nFS;
        double avgSS = (double)sumTWss / nSS;
        out << "Flexible Sequence (FS) Average WT: " << avgFS << " timesteps\n";
        out << "Strict Sequence (SS) Average WT: " << avgSS << " timesteps\n";
        if (avgSS > 0)
            out << "=> " << 100.0 * (avgSS - avgFS) / avgSS << "% latency reduction via FS\n";
        else
            out << "=> latency reduction via FS: N/A (SS average wait is 0)\n";
    }
    else
    {
        out << "Flexible Sequence (FS) Average WT: " << (nFS > 0 ? (double)sumTWfs / nFS : 0.0) << " timesteps (" << nFS << " cars)\n";
        out << "Strict Sequence (SS) Average WT: " << (nSS > 0 ? (double)sumTWss / nSS : 0.0) << " timesteps (" << nSS << " cars)\n";
        out << "=> latency reduction via FS: N/A (needs both FS and SS cars)\n";
    }

    // ---------------- bonus statistics ----------------
    if (bonusEnabled)
    {
        out << "\n----------------------  Bonus Statistics  ----------------------\n";
        out << "VIP cars: " << nVip << " | Avg TW (VIP) = " << (nVip > 0 ? (double)twVip / nVip : 0.0)
            << " timesteps | Avg TW (normal cars) = " << (nNormal > 0 ? (double)twNormal / nNormal : 0.0) << " timesteps\n";
        out << "COMBO cars: " << nCombo << " (finished " << nComboDone << ") | Avg TW (combo) = "
            << (nCombo > 0 ? (double)twCombo / nCombo : 0.0) << " timesteps | Avg combo service = "
            << (nComboDone > 0 ? (double)tsCombo / nComboDone : 0.0) << " timesteps\n";
        double rbU = (nRB > 0 && T > 0) ? 100.0 * utilRB / (nRB * T) : 0.0;
        out << "REMOTE cars: " << nRemote << " | Avg wait for a rescue bay = "
            << (nRemote > 0 ? (double)rmotWait / nRemote : 0.0) << " timesteps | Avg rescue trip = "
            << (nRemote > 0 ? (double)rescueTrip / nRemote : 0.0) << " timesteps | Rescue Bay Utilization (RB) = " << rbU << "%\n";
    }

    out.close();
    return true;
}
