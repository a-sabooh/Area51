// ============================================================
// Interfaces.h  -  MayDay-404 FACADE SIGNATURES (declarations only)
// Each member implements ONLY their own section, in their own .cpp.
// Method names are the ones the manual requires; extra methods
// marked [integration] are what the Game Loop will call.
// Everything inside a class is written FROM SCRATCH (no STL containers).
//
// Member 1's, Member 2's and Member 3's classes live in their own
// full headers (they need private members), so this file includes them.
// ============================================================
#ifndef INTERFACES_H
#define INTERFACES_H

#include "Types.h"

// ############################################################
// MEMBER 1  -  Modules 1, 4, 5 + flight lifecycle (Module 10)
// Files: Registration.h/.cpp, HashTable.h/.cpp, BSTflight.h/.cpp,
//        AVLflight.h/.cpp, FlightManager.h/.cpp
// ############################################################
#include "FlightManager.h"
#include "AVLflight.h"
#include "BSTflight.h"
#include "HashTable.h"
#include "Registration.h"
#include "FlightUtil.h"


// ############################################################
// MEMBER 2  -  Modules 2, 3, 11 + game UI / flow (Module 10)
// Files: EmergencyLanding.h/.cpp, CommandHistory.h/.cpp,
//        LeaderBoard.h/.cpp, GameUI.h/.cpp, main.cpp
// (ScenarioData and GameRules are defined in LeaderBoard.h)
// ############################################################
#include "EmergencyLanding.h"
#include "CommandHistory.h"
#include "LeaderBoard.h"
#include "GameUI.h"

// ############################################################
// MEMBER 3  -  Modules 6, 7, 8, 9 + threat events (Module 10)
// Files: SpaceGraph.h/.cpp, RadarSweep.h/.cpp, RouteFinder.h/.cpp,
//        RadarMST.h/.cpp, ThreatManager.h/.cpp
// ############################################################
#include "SpaceGraph.h"
#include "RadarSweep.h"
#include "RouteFinder.h"
#include "RadarMST.h"
#include "ThreatManager.h"

#endif // INTERFACES_H