// ============================================================
// FlightUtil.h  -  small helpers shared by all Member 1 files
// (printing a flight, trimming/splitting text, parsing numbers)
// Uses only <string>, <iostream>, <iomanip>.
// ============================================================
#ifndef FLIGHTUTIL_H
#define FLIGHTUTIL_H

#include <string>
#include "Types.h"

// A Flight with every field set to a safe default value.
Flight      makeBlankFlight();

// Text for the enums in Types.h
std::string priorityName(int level);
std::string statusName(int status);

// One table header + one table row for a flight (used by all displays)
void        printFlightHeader();
void        printFlightRow(const Flight* f);

// Text helpers used by the file loaders and the menu prompts
std::string trimText(const std::string& text);
int         splitFields(const std::string& line, char separator,
                        std::string fields[], int maxFields);
bool        parseInt(const std::string& text, int& value);

#endif // FLIGHTUTIL_H
