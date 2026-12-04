# MayDay-404: Real-Time Console Aviation Simulator

**Course:** CL2001 Data Structures, BCS 3, Fall 2026
**Campus:** FAST-NUCES Faisalabad-Chiniot

## About the Game

You are the **Chief Routing Officer (CRO)** of BlackBox airline during an island-wide air emergency over BitLand. Land flights, counter hijacks, cyber attacks and war events, find missing flights, and survive **30 ticks** without losing credibility.

The game is a turn-based console program. Every turn you get **2 actions**, then you end the turn to advance the tick. Every data structure in the project is built from scratch, with **no STL containers**.

## Team

| Member | Name | Roll No. | Part |
|---|---|---|---|
| 1 | Amtul Sabooh Basit | 25F-0786 | Registry, hash table, BST, AVL, flight lifecycle |
| 2 | Aleena Farzand | 25F-0571 | Landing queue and heap, command history and undo, game UI, leaderboard |
| 3 | Mahnoor Nadeem | 25F-0714 | Airspace graph, BFS/DFS, Dijkstra, MST, threat events |

## How to Win and Lose

- **Win:** survive all 30 ticks.
- **Lose:** any of these ends the game:
  - a flight crashes
  - a hijack goes unresolved
  - a cyber breach happens
  - a war event is not countered
  - credibility drops to zero

## Credibility and Scoring

You start with **100** credibility (maximum 200). All values are loaded from `rules.txt`.

| Event | Change |
|---|---|
| Safe landing | +2 |
| Hijack countered | +20 |
| Cyber attack countered | +15 |
| War event countered | +30 |
| Missing flight found | +20 |
| Wrong command | -5 (-10 while the Control Tower is degraded) |
| Failed hijack counter | -20 |
| Failed cyber counter | -15 |
| Emergency flight sent to a non-emergency runway (04 or 17) | -10 |
| Crash | -50 |

## Menu Commands

| # | Command | # | Command |
|---|---|---|---|
| 01 | Register Aircraft | 13 | Display Pending Arrivals |
| 02 | Register Crew Member | 14 | Display Crew Members |
| 03 | Search Flight by Call Sign | 15 | Display Flight Records |
| 04 | Add Normal Arrival | 16 | Display Airspace Network |
| 05 | Add Emergency Arrival | 17 | BFS Radar Sweep |
| 06 | Process Next Landing | 18 | DFS Sector Traversal |
| 07 | Clear Flight for Runway | 19 | Search for Missing Flight |
| 08 | Reroute Flight | 20 | Find Fastest Route to Runway |
| 09 | Intercept Aircraft | 21 | Generate Minimum Radar Coverage |
| 10 | Escalate Priority | 22 | Compare BST and AVL Heights |
| 11 | Counter Cyber Attack | 23 | End Turn / Advance Tick |
| 12 | Undo Last Command | 24 | Exit to Main Menu |

## Priority Levels

Lower number means more urgent.

| Level | Type | Level | Type |
|---|---|---|---|
| 1 | War | 6 | Medical |
| 2 | Hijack | 7 | Weather |
| 3 | Cyber | 8 | Mechanical |
| 4 | Missing | 9 | Normal |
| 5 | Fuel | | |

Normal arrivals (priority 9) wait in a FIFO queue. Every other priority goes into an emergency min-heap. When you process a landing, the normal queue is served first, otherwise the most urgent emergency is taken.

**Emergency runways** are Runway 09 and Runway 12.

## Tick Rules

On every tick, each flight that has arrived:

1. loses 1 fuel, and its timers go up by 1
2. a cleared flight whose trip time is over becomes **LANDED**
3. a flight with 0 fuel becomes **CRASHED**
4. an unresolved flight escalates when its timer runs out: fuel 5 ticks, medical 4, weather 4, mechanical 5, normal 8

Threat time windows: War 2 ticks, Hijack 3 ticks, Cyber 3 ticks.

## Data Structures Used

Everything is implemented from scratch.

| Structure | Where it is used | Files |
|---|---|---|
| Singly linked list | Active flights, retired flights, crew records | `Registration` |
| Hash table (open addressing, linear probing, size 101, tombstone deletion) | Fast flight lookup by callsign | `HashTable` |
| Binary Search Tree | Flight manifest sorted A-Z by callsign | `BSTflight` |
| AVL tree | Self-balancing flight index (4 rotations) | `AVLflight` |
| Linked-list queue (FIFO) | Normal landing arrivals | `EmergencyLanding` |
| Array-based min-heap | Emergency arrivals (priority, then arrival tick) | `EmergencyLanding` |
| Doubly linked list | Command history log | `CommandHistory` |
| Linked-list stacks | Undo and redo | `CommandHistory` |
| Graph (adjacency list + adjacency matrix) | Airspace network | `SpaceGraph` |
| Circular queue | BFS radar sweep | `RadarSweep` |
| Linked stack | DFS sector traversal | `RadarSweep` |
| Min-heap + Dijkstra | Fastest route to a runway | `RouteFinder` |
| Min-heap + Prim's algorithm | Minimum radar coverage (MST) | `RadarMST` |
| Linked lists | Missing flights and active threats | `ThreatManager` |

## Project Structure

```
mayday.cpp            Entry point (starts the game)
Types.h               Shared structs, enums and constants
Interfaces.h          Facade signatures for all three members

Member 1
  Registration        Flight and crew lists
  HashTable           Callsign lookup
  BSTflight           Sorted manifest
  AVLflight           Balanced index
  FlightManager       Flight lifecycle facade (keeps all structures in sync)
  FlightUtil          Printing, trimming, splitting and number parsing helpers

Member 2
  EmergencyLanding    FIFO queue + emergency heap
  CommandHistory      Command log, undo and redo
  LeaderBoard         Loads scenario and rules, saves and ranks results
  GameUI              Menu, game loop, command handlers

Member 3
  SpaceGraph          Airspace graph
  RadarSweep          BFS and DFS
  RouteFinder         Dijkstra routes
  RadarMST            Prim's MST and verification
  ThreatManager       Hijack, cyber, war and missing-flight events
```

## Data Files

Keep these in the same folder as the executable.

| File | Purpose |
|---|---|
| `flights.txt` | Initial flights: `Callsign|Type|Airline|From|To|Passengers|Fuel|CurrentSector|AssignedRunway|Priority|ArrivalTick` |
| `crew.txt` | Crew: `EmployeeID|Name|Role|AssignedCallsign` |
| `Airspace.txt` | Sectors and corridors: `SECTOR|name` and `CORRIDOR|from|to|travel time` |
| `scenario.txt` | Scheduled events: `Tick|EventType|Target` |
| `rules.txt` | Game settings such as max ticks, penalties and gains |
| `gamemenu.txt` | Text of the main menu |
| `about.txt` | Text of the About screen |
| `leaderboard.txt` | Saved results (created and updated by the game) |

Lines starting with `#` are comments. Lines that cannot be parsed are skipped with an error message, and the rest of the file still loads. If a file is missing or corrupt, built-in defaults are used where available.

### Scenario events

| Tick | Event | Target |
|---|---|---|
| 5 | Hijack | BB-876 |
| 9 | Cyber | Syntax Sector (West) |
| 12 | Fuel | BB-437 |
| 18 | Missing | PK404 |
| 25 | War | NA-640 |
| 25 | War | NA-429 |

### Airspace network

The network has 11 sectors: Control Tower, Air Segment (North), Syntax Sector (West), Cache Fly (East), Alpha Tree (South), Restricted Zone, Holding Pattern Delta, and Runways 12, 04, 17 and 09. Corridors are two-way and the weight is the travel time in ticks. A cyber attack can disable a corridor until you counter it.

## How to Build and Run

All `.cpp` files must be compiled together.

**g++ (command line)**

```
g++ -std=c++11 *.cpp -o mayday
./mayday
```

**Visual Studio**

1. Create an empty C++ Console project.
2. Add all `.cpp` and `.h` files.
3. Build and run.
4. Put the `.txt` files in the project's working directory.

## Leaderboard

Each finished game is appended to `leaderboard.txt` in this format:

```
ID|CRO name|WIN or LOSE|credibility|ticks survived|crashes|hijacks|breaches|date
```

Results are ranked by: **Win first, then higher credibility, then more ticks, then date.**

## Restrictions Followed

- No STL containers (`vector`, `list`, `map`, `queue`, `stack` and so on).
- Only `iostream`, `fstream`, `string`, `iomanip` and `cstdlib` are used.
- Classes that own raw memory have copying disabled and free everything in their destructors.
