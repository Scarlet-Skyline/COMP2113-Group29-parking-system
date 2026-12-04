## Parking Lot Management System

COMP2113 group project, Group 29

A text-based parking lot system written in C++. It keeps track of which cars are parked,
puts cars in a waiting queue when the car park is full, works out the parking fee when a
car leaves (with discounts if the driver spent money in the mall), and saves everything to
a file so nothing is lost when the program is closed.

## Team

| Name | UID | GitHub | Main work |
|------|-----|--------|-----------|
| Zhang Xiaoye | 3036482254 | Scarlet-Skyline | Program structure, main.cpp, menus, Makefile, first version of saving/loading |
| Cai Ka Yu (JC) | 3036220888 | gwmjc | ParkingLot, exit log |
| Fu Chit Wa (Albert) | 3036590764 | FCW412 | Plate validation, fee calculation, Vehicle, time functions |
| Temirlan Yedil | 3036384701 | Temir2005 | Linux testing, testing report, bug fixes, documentation |
| Lang Miaoyuan | 3036662543 | Langmia1 | Documentation, learning materials |
| Fu Guohao (John) | 3036696790 | J66481 | Demo video |

## Demo video

https://youtu.be/DkkMoehEVos

## Features

- 10 parking spaces. When the car park is full, new cars join a waiting queue
  (first come, first served) and get in automatically when a space opens up.
- Plate checking based on Hong Kong plate rules. Lower-case input is turned into upper case.
- Parking fee calculated on exit, with a discount if the driver spent enough in the mall.
- Users can leave the queue (cancel) if they don't want to wait.
- Admin mode (password protected) to see all parked and queued cars, see the exit log
  sorted by exit time, and clear the log.
- All data is saved to `parking_data.txt` and loaded again the next time the program starts.

## How the coding requirements are implemented

| Requirement | Where / how |
|---|---|
| Data structures | `std::vector<std::unique_ptr<Vehicle>>` for parked cars and `std::queue<std::unique_ptr<Vehicle>>` for the waiting queue (`ParkingLot.h`), `std::stack<ExitRecord>` for the exit log (`ExitLog.h`), copied into a `std::vector` and sorted with `std::sort` when the admin views it |
| Dynamic memory | Each car is created with `new` and owned by a `std::unique_ptr` (`ParkingLot.cpp`), so it is deleted automatically when it leaves the car park; cars move from the queue to the car park with `std::move` |
| File I/O | `Persistence.cpp`: `load()` reads `parking_data.txt` with `std::ifstream` and `std::istringstream` when the program starts; `save()` writes it with `std::ofstream` when leaving a menu and before the program exits |
| Multi-file structure | Header files in `include/`, implementations in `src/`, `main.cpp` as the entry point, everything built with the `Makefile` |
| Modular functions and menus | Main menu with User mode (entry, exit, cancel queue) and password-protected Admin mode (view cars and queue, view exit log, clear log); each feature is its own function |
| Non-syllabus C++ topic | Smart pointers and move semantics (`std::unique_ptr`, `std::move`); explained with code from this project in `LEARNING_MATERIALS.md` |

## Header-only libraries

None. The project only uses the C++ standard library.

## How to compile and run (CS Academy server)

1. Log in to the CS Academy server (connect to HKUVPN first if you are off campus):
   ```
   ssh <your_cs_username>@academy11.cs.hku.hk
   ```
2. Clone the repository and go into the project folder:
   ```
   git clone https://github.com/Scarlet-Skyline/COMP2113-Group29-parking-system.git
   cd COMP2113-Group29-parking-system
   ```
3. Compile with the Makefile (uses `g++ -std=c++17 -Wall -Wextra`):
   ```
   make
   ```
   The code also compiles with `g++ -pedantic-errors -std=c++17`.
4. Run the program:
   ```
   ./parking_system.exe
   ```
   The program shows a short intro animation (about 4 seconds) at the start. To skip it:
   ```
   SKIP_SPLASH=1 ./parking_system.exe
   ```
5. `make clean` removes the compiled files.

We tested this on academy11 (Ubuntu 22.04, g++ 11.4). Run the program from the project
folder, because it reads and writes `parking_data.txt` in the folder you start it from.

## How to use it

From the main menu choose:

- `2` **User mode**: vehicle entry, vehicle exit, cancel queue
- `1` **Administrator mode**: password is `COMP2113_G29_Parking`
- `0` **Exit**: saves the data and closes the program

After each action, type `0` to go back to the menu.

### Plate rules

A plate is accepted if it:

- has 1 to 8 characters (spaces count)
- only uses letters A–Z and digits 0–9, with no I, O or Q
- has at least one letter (so "1234" is not a plate)
- has no space at the start or end, and never two spaces in a row
- does not contain "VV", and has no more than 4 of the same character in a row

Examples: `AB1234`, `EF 99` and `cd5678` (saved as CD5678) are fine; `IO12`, `VV1234`,
`AAAAA1` and `123456789` are rejected.

### Fees

Fees are worked out from the entry time to the exit time, rounded **up** to whole hours
(so 10 minutes counts as 1 hour). The day and time of **entry** decide which rule is used.

| | Weekday (Mon–Fri) | Weekend (Sat–Sun) |
|---|---|---|
| Price per hour | 20 HKD | 24 HKD |
| Discount | Spend 300 HKD or more: 2 free hours (4 free hours if the car came in at 17:00 or later) | Spend 400 HKD or more: 2 free hours |

When a car leaves, the program asks how much the driver spent. Type `0` if nothing.

Example: a car parked Monday 10:00–21:53 is 12 hours, so 12 × 20 = 240 HKD.
If the driver spent 300 HKD it is (12 − 2) × 20 = 200 HKD.

The program uses the real system clock, so a car that just came in always costs about one
hour. To try longer stays, close the program, edit the entry time in `parking_data.txt`,
and start it again.

## Save file

Everything is stored in `parking_data.txt`, one line per item:

```
P SSYH38 2026 11 28 14 54                      parked car: plate, year, month, day, hour, minute
Q RS5 2026 11 30 21 39                         car in the waiting queue
E AB1234 2026 11 30 21 31 2026 11 30 21 39 20  exit log: plate, entry time, exit time, fee
```

A space in a plate is saved as `_` (e.g. `EF 99` is saved as `EF_99`) and turned back
into a space when the file is loaded.

## Project structure

```
main.cpp              start of the program, main menu, loading and saving
include/              header files
src/
  UserMenu.cpp        entry, exit and cancel queue
  AdminMenu.cpp       admin menu
  AdminAuth.cpp       admin password check
  ParkingLot.cpp      parked cars (vector) and waiting queue (queue)
  Vehicle.cpp         one car: plate and times
  ExitLog.cpp         exit log (stack), sorted by exit time when shown
  FeeCalculator.cpp   hours and fee
  PlateValidator.cpp  plate rules
  TimeUtils.cpp       date and time helpers
  Persistence.cpp     saving and loading parking_data.txt
include/Constants.h   capacity, prices, discount rules, admin password
Makefile
```

Cars are stored with `std::unique_ptr`, so memory is freed automatically when a car leaves.

## Testing

We tested the whole program by hand on the HKU Linux server, including the fees, the
discounts, invalid input and saving/loading.

Known small issues that are still open:

- very large fees are shown like `3.08406e+08`
- `make clean` creates an empty file called `nul` on Linux
- the headings in the admin exit log don't line up with the columns

## Other documents

- `TESTING_REPORT.md`: how we tested the program, all test cases and results
- `LEARNING_MATERIALS.md`: the C++ features we learned and used in this project
- `AI_USAGE.md`: how much AI was used in the project
