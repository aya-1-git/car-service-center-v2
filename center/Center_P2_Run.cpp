#include "Center.h"

// The real simulation (Phase 2). One loop iteration = one timestep, starting at 1.
// Order inside a timestep:
//   1. services that ended           2. diagnoses that ended
//   3. arrivals from IDLE            4. early cars whose appointment time came
//   5. random cancel from LATE       6. random rescheduling of an early car
//   7. early boost (REDY empty)      8. late cars -> REDY (max 2)
//   9. REDY -> free diagnosis bays  10. WAIT lists -> free service bays
//  11. statistics + printing
// BONUS: step 2b finishes rescues, step 3b sends free rescue bays to the RMOT cars.
bool Center::runSimulation(bool interactive)
{
    const int MAX_STEPS = 1000000;                   // safety guard against an endless loop

    currentTimestep = 1;
    simTime = 0;

    while (!allCarsDone() && currentTimestep <= MAX_STEPS)
    {
        int t = currentTimestep;
        onTimeThisStep = 0;

        finishServicesP2(t);
        finishDiagnosisP2(t);
        finishRescue(t);                             // BONUS: rescued cars are back in the center

        arriveFromIdle(t);
        dispatchRescue(t);                           // BONUS: free rescue bays leave for the RMOT cars
        releaseEarlyToReady(t);
        cancelRandomLateP2(t);
        rescheduleEarly(t);
        earlyBoost(t);
        moveLateToReadyP2(t);

        assignReadyToDiagP2(t);
        assignWaitToBaysP2(t);

        // bay utilization: how many bays (wash: slots) are busy in this timestep
        utilDU += busyDU;
        utilMU += busyMU;
        utilEU += busyEU;
        utilWU += busyWUSlots;
        utilRB += busyRB;
        simTime = t;

        if (interactive)
        {
            printState(t);
            if (bonusEnabled)
                printBonusState(t);
            ui.waitForKey();
        }
        currentTimestep++;
    }

    if (!allCarsDone())
    {
        std::cout << "Warning: stopped at " << MAX_STEPS
            << " timesteps and not all cars are done." << std::endl;
        return false;
    }
    return true;
}

// Asks the user for the mode and the file names, then loads, simulates and writes the output file.
void Center::runPhase2()
{
    bool interactive = ui.readInteractiveMode();

    char inName[260];
    char outName[260];
    ui.readFileName("Enter the input file name: ", inName, 260);
    ui.readFileName("Enter the output file name: ", outName, 260);

    if (!loadInputFile(inName))
    {
        ui.printMessage("Error: the input file cannot be opened or its format is wrong.");
        return;
    }

    if (!interactive)
        ui.printMessage("Simulation Starts in Silent mode ...");

    if (!runSimulation(interactive))
    {
        ui.printMessage("Error: the simulation did not finish, so there is no output file.");
        return;
    }

    if (!writeOutputFile(outName))
    {
        ui.printMessage("Error: the output file cannot be created.");
        return;
    }
    ui.printMessage("Simulation ends, Output file created");
}
