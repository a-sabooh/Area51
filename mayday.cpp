// ============================================================
// mayday.cpp  -  MayDay-404 entry point
// All game logic lives in the module files (Registration, HashTable,
// BSTflight, AVLflight, FlightManager, EmergencyLanding, CommandHistory,
// LeaderBoard, GameUI, SpaceGraph, RadarSweep, RouteFinder, RadarMST,
// ThreatManager). This file only starts the game.
// ============================================================
#include <iostream>
#include "GameUI.h"

using namespace std;

int main()
{
    GameUI game;

    // Display the main menu and start the game.
    game.run();

    return 0;
}
