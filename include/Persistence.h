// Persistence.h
// File I/O for the parking lot state.
//
// Plain text, three files in one folder (default "data"), one record per line:
//   parked_vehicles.txt   <plate> <y> <m> <d> <h> <min>
//   waiting_queue.txt     <plate> <y> <m> <d> <h> <min>   (front of queue first)
//   exit_log.txt          <plate> <entry y m d h min> <exit y m d h min> <fee>
//                         (earliest exit first)
//
// Loading uses the existing ParkingLot::restore* functions, so the
// validation rules (plate format, capacity, duplicates) are still applied.

#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>

#include "Constants.h"
#include "ParkingLot.h"

namespace Persistence
{
    //! Save the state of `lot` into the folder `dir`. Returns false on I/O failure.
    bool save(const ParkingLot &lot, const std::string &dir = dataDir);

    //! Load the files in folder `dir` into `lot`. Returns false only if none
    //! of the three files exist.
    bool load(ParkingLot &lot, const std::string &dir = dataDir);
}

#endif // PERSISTENCE_H
