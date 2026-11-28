// ============================================================
// FlightUtil.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>
#include "FlightUtil.h"

using namespace std;

// ------------------------------------------------------------
// A Flight with every field initialised (plain ints in a struct
// are NOT zero by default, so we always start from this).
// ------------------------------------------------------------
Flight makeBlankFlight()
{
    Flight f;
    f.callsign        = "";
    f.aircraftType    = "";
    f.airline         = "";
    f.origin          = "";
    f.destination     = "";
    f.passengerCount  = 0;
    f.fuelRemaining   = 0;
    f.currentSector   = "";
    f.assignedRunway  = "";
    f.arrivalTick     = 0;
    f.priorityLevel   = PRI_NORMAL;
    f.status          = STATUS_ACTIVE;
    f.route.length    = 0;
    f.route.totalCost = 0;
    f.route.valid     = false;
    for (int i = 0; i < MAX_ROUTE_LEN; i++)
    {
        f.route.sectorIndex[i] = -1;
    }
    f.routeStep       = 0;
    f.ticksUnresolved = 0;
    return f;
}

string priorityName(int level)
{
    switch (level)
    {
        case PRI_WAR:        return "WAR";
        case PRI_HIJACK:     return "HIJACK";
        case PRI_CYBER:      return "CYBER";
        case PRI_MISSING:    return "MISSING";
        case PRI_FUEL:       return "FUEL";
        case PRI_MEDICAL:    return "MEDICAL";
        case PRI_WEATHER:    return "WEATHER";
        case PRI_MECHANICAL: return "MECHANICAL";
        case PRI_NORMAL:     return "NORMAL";
        default:             return "UNKNOWN";
    }
}

string statusName(int status)
{
    switch (status)
    {
        case STATUS_ACTIVE:      return "ACTIVE";
        case STATUS_CLEARED:     return "CLEARED";
        case STATUS_LANDED:      return "LANDED";
        case STATUS_CRASHED:     return "CRASHED";
        case STATUS_INTERCEPTED: return "INTERCEPTED";
        default:                 return "UNKNOWN";
    }
}

void printFlightHeader()
{
    cout << left
         << setw(10) << "Callsign"
         << setw(17) << "Type"
         << setw(23) << "Sector"
         << setw(17) << "Runway"
         << setw(6)  << "Fuel"
         << setw(12) << "Priority"
         << setw(13) << "Status"
         << "ArrTick" << right << endl;
    cout << string(98, '-') << endl;
}

void printFlightRow(const Flight* f)
{
    if (f == NULL)
    {
        return;
    }
    cout << left
         << setw(10) << f->callsign
         << setw(17) << f->aircraftType
         << setw(23) << f->currentSector
         << setw(17) << f->assignedRunway
         << setw(6)  << f->fuelRemaining
         << setw(12) << priorityName(f->priorityLevel)
         << setw(13) << statusName(f->status)
         << f->arrivalTick << right << endl;
}

// ------------------------------------------------------------
// Remove spaces / tabs / \r / \n from both ends of a string.
// (\r matters: files saved on Windows end every line with \r\n)
// ------------------------------------------------------------
string trimText(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t' ||
                            text[start] == '\r' || text[start] == '\n'))
    {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' ||
                            text[end] == '\r' || text[end] == '\n'))
    {
        end--;
    }
    if (start > end)
    {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// ------------------------------------------------------------
// Split "a|b|c" into fields[0]="a", fields[1]="b", fields[2]="c".
// Returns the TOTAL number of fields found (even if it is more
// than maxFields; only the first maxFields are stored).
// ------------------------------------------------------------
int splitFields(const string& line, char separator, string fields[], int maxFields)
{
    int count = 0;
    string current = "";

    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == separator)
        {
            if (count < maxFields)
            {
                fields[count] = trimText(current);
            }
            count++;
            current = "";
        }
        else
        {
            current += line[i];
        }
    }
    if (count < maxFields)
    {
        fields[count] = trimText(current);
    }
    count++;
    return count;
}

// ------------------------------------------------------------
// Convert text to an int WITHOUT exceptions (no stoi).
// Accepts an optional leading '-', then digits only.
// ------------------------------------------------------------
bool parseInt(const string& text, int& value)
{
    if (text.length() == 0 || text.length() > 9)
    {
        return false;
    }

    int i = 0;
    bool negative = false;
    if (text[0] == '-')
    {
        negative = true;
        i = 1;
        if (text.length() == 1)
        {
            return false;
        }
    }

    int result = 0;
    while (i < (int)text.length())
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return false;
        }
        result = result * 10 + (text[i] - '0');
        i++;
    }

    if (negative)
    {
        value = -result;
    }
    else
    {
        value = result;
    }
    return true;
}
