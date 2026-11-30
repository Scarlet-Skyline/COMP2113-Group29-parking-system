// Persistence.cpp

#include "Persistence.h"

#include <ctime>
#include <fstream>
#include <sstream>
#include <string>

#include "TimeUtils.h"

namespace
{

// Convert a std::time_t to the broken-down DateTime used by the rest of the
// program.  localtime_s / localtime_r make this thread-safe.
DateTime timeTToDateTime(std::time_t t)
{
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    DateTime d{};
    d.year   = tmv.tm_year + 1900;
    d.month  = tmv.tm_mon + 1;
    d.day    = tmv.tm_mday;
    d.hour   = tmv.tm_hour;
    d.minute = tmv.tm_min;
    return d;
}

// Write a time as "<y> <m> <d> <h> <min>".
void writeTime(std::ostream &out, const DateTime &d)
{
    out << d.year << ' ' << d.month << ' ' << d.day << ' '
        << d.hour << ' ' << d.minute;
}

// Read a time written by writeTime(). Returns false if a number is missing.
bool readTime(std::istream &in, DateTime &d)
{
    in >> d.year >> d.month >> d.day >> d.hour >> d.minute;
    return !in.fail();
}

// Read "<plate> <time>" lines from one file. If queued is true the cars go
// back into the waiting queue, otherwise into the parking spaces.
// Returns false if the file could not be opened.
bool loadVehicles(ParkingLot &lot, const std::string &path, bool queued)
{
    std::ifstream in(path);
    if (!in)
    {
        return false;
    }

    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream iss(line);
        std::string plate;
        DateTime d{};
        if (iss >> plate && readTime(iss, d))
        {
            if (queued)
            {
                lot.restoreQueuedVehicle(plate, d);
            }
            else
            {
                lot.restoreParkedVehicle(plate, d);
            }
        }
    }
    return true;
}

// Read the exit log file. Returns false if the file could not be opened.
bool loadExitLog(ParkingLot &lot, const std::string &path)
{
    std::ifstream in(path);
    if (!in)
    {
        return false;
    }

    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream iss(line);
        std::string plate;
        DateTime e{}, x{};
        double fee = 0.0;
        if (iss >> plate && readTime(iss, e) && readTime(iss, x) && iss >> fee)
        {
            ExitRecord r;
            r.licensePlate = plate;
            r.entryTime    = toTimeT(e);
            r.exitTime     = toTimeT(x);
            r.fee          = fee;
            lot.restoreExitRecord(r);
        }
    }
    return true;
}

} // namespace

namespace Persistence
{

bool save(const ParkingLot &lot, const std::string &dir)
{
    std::ofstream parked(dir + "/parked_vehicles.txt");
    std::ofstream waiting(dir + "/waiting_queue.txt");
    std::ofstream exits(dir + "/exit_log.txt");
    if (!parked || !waiting || !exits)
    {
        return false;
    }

    for (const VehicleInfo &v : lot.getParkedSnapshot())
    {
        parked << v.plate << ' ';
        writeTime(parked, v.when);
        parked << '\n';
    }

    // getWaitingSnapshot() starts from the front of the queue.
    for (const VehicleInfo &v : lot.getWaitingSnapshot())
    {
        waiting << v.plate << ' ';
        writeTime(waiting, v.when);
        waiting << '\n';
    }

    // sortedExitRecords() walks the stack and returns earliest-first, which
    // is exactly what we want to write out.
    for (const ExitRecord &r : lot.sortedExitRecords())
    {
        exits << r.licensePlate << ' ';
        writeTime(exits, timeTToDateTime(r.entryTime));
        exits << ' ';
        writeTime(exits, timeTToDateTime(r.exitTime));
        exits << ' ' << r.fee << '\n';
    }

    // close() flushes the files, so a write error shows up here.
    parked.close();
    waiting.close();
    exits.close();
    return !parked.fail() && !waiting.fail() && !exits.fail();
}

bool load(ParkingLot &lot, const std::string &dir)
{
    // Each file is optional. Parked cars must be loaded before the queue so
    // the capacity check in restoreParkedVehicle() is right.
    bool found = false;
    if (loadVehicles(lot, dir + "/parked_vehicles.txt", false))
    {
        found = true;
    }
    if (loadVehicles(lot, dir + "/waiting_queue.txt", true))
    {
        found = true;
    }
    if (loadExitLog(lot, dir + "/exit_log.txt"))
    {
        found = true;
    }
    return found;
}

} // namespace Persistence
