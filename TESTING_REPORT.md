# Testing Report

COMP2113 Group 29 – Parking Lot Management System

## 1. Test strategy and design

We tested the program as a whole by running it in the terminal and using it the way a
real user would, going through the menus and typing inputs. We did not write separate
unit tests; instead we checked what the program prints on screen and what it saves to
`parking_data.txt`.

Since the project has to run on Linux, all tests were done on the HKU CS academy server
(academy11, Ubuntu 22.04, g++ 11.4.0) after a clean build with our Makefile
(`make clean && make`). We tested two versions: `main` (commit `edcecfb`) and
`albert-branch` (commit `ee1784e`), which adds the purchase amount question when a car
leaves. Each branch was put in its own folder so they did not share a save file. 

Most of the tests on `main` were done in one continuous session, simulating a normal day in the car parking lot: cars come in, the car park fills up, a queue forms, cars leave and queued cars get in, then the admin checks the records and the program is restarted. This way the tests are close to how the system would really be used. Before each test we wrote down
the expected outcomes (based on the fee rules in `Constants.h`) and then compared them with what the program actually printed.

Because the program uses the real clock, a car that just entered always costs about one
hour. To test longer stays, weekends and the evening rule, we edited `parking_data.txt` to give some cars earlier entry times before starting the program.

After the first round of testing we fixed the three most important bugs (see section 4)
and tested again using the latest `main` (commit `6754010`).

We used Claude (AI) to help come up with test cases and work out the expected fees.
All tests were run by hand on the server. 

## 2. Test cases

### main branch

| # | What we did (input) | Expected | Actual | Result |
|---|---------------------|----------|--------|--------|
| 1 | `make clean && make` | Builds without errors | Built with 0 errors and 0 warnings | Pass |
| 2 | Start the program (4 cars already in the save file) | Data loads, 6 spaces left | "Remaining parking spaces: 6" | Pass |
| 3 | Main menu: `abc` | "Invalid choice" message | Input ignored, but the message is cleared instantly so nothing is shown | Fail |
| 4 | Entry: `AB1234` | Car enters, 5 spaces left | "Welcome, plate AB1234, entry hour 21, remaining spaces 5." | Pass |
| 5 | Entry: `cd5678` | Saved as CD5678 | Accepted as CD5678 | Pass |
| 6 | Entry: `AB1234` again | Rejected (already inside) | Rejected | Pass |
| 7 | Entry: `IO12`, `VV1234`, `AAAAA1`, `123456789`, `AB-12` | All rejected | "Invalid HK plate format." for all five | Pass |
| 8 | Entry: `EF 99` (with a space) | Accepted | "Welcome, plate EF 99 ..." | Pass |
| 9 | Entry: `GH1`, `JK2`, `LM3` | Car park full (0 spaces) | 0 spaces left | Pass |
| 10 | Entry: `RS5` when full | Joins the queue | "Sorry, the parking lot is full. Now joining the queue. Current number of queued vehicles: 1." | Pass |
| 11 | Entry: `TU6`, then `RS5` again | TU6 queued; RS5 rejected | "Vehicle is already in the waiting queue..." | Pass |
| 12 | Exit: `AB1234` (parked 21:31–21:39) | 1 hour, 20 HKD, RS5 gets in | "Parking duration: 1 hour(s). Fee: 20 HKD." and "Queued vehicle RS5 has been admitted automatically" | Pass |
| 13 | Exit: `ZZ999` | Rejected (not parked) | "Vehicle has not entered..." | Pass |
| 14 | Cancel queue: `TU6`, twice | Cancelled, then not found | "Queue status for TU6 cancelled..." then "This vehicle is not in the waiting queue." | Pass |
| 15 | Exit: `YGT556` (entered Saturday 14:31, left Monday 21:41) | 56 h × 24 = 1344 HKD | "Parking duration: 56 hour(s). Fee: 1344 HKD." | Pass |
| 16 | Admin password: `hello` | Access denied | "Wrong password. Access denied." | Pass |
| 17 | Admin: view parked cars and queue | 9 cars, empty queue | 9 cars listed, queue "(none)" | Pass |
| 18 | Admin: view exit log | AB1234 (20) and YGT556 (1344) | Both shown with correct fees, but the headings don't line up with the columns | Pass |
| 19 | Admin: clear log, `n` then `y` | Cancel, then clear | "Cancelled", then "Exit log cleared" | Pass |
| 20 | Admin menu: `9` | "Invalid choice" message | Nothing shown, same as test 3 | Fail |
| 21 | Quit with `0`, then `cat parking_data.txt` | All parked cars saved | 9 cars in the file | Pass |
| 22 | Restart and view parked cars | Same 9 cars as before | 8 cars correct, but `EF 99` came back as `EF` with entry hour 30 | Fail |
| 23 | Exit: `EF 99` after restart | Normal exit | "Vehicle has not entered" | Fail |
| 24 | Exit: `EF` | About 1 hour, 20 HKD | "Parking duration: 15420280 hour(s). Fee: 3.08406e+08 HKD." | Fail |
| 25 | Ctrl+D at the main menu | Exits and saves | "Input closed. Exiting program." | Pass |

### albert-branch (purchase discount)

Albert's branch only changes the exit part of `UserMenu.cpp` (plus comments); the other
files are the same as `main`, which we checked with `git diff`. So here we mainly tested
the new purchase feature. We put 7 cars with chosen entry times into the save file and
let them leave at around 21:55 on Monday 30 Nov.

Rules: weekday 20 HKD/h, spending 300+ gives 2 free hours (4 if the car came in at 17:00
or later); weekend 24 HKD/h, spending 400+ gives 2 free hours. Hours are rounded up.

| # | Car (entry time) | Purchase | Expected | Actual | Result |
|---|------------------|----------|----------|--------|--------|
| 26 | WDA1 (Mon 10:00) | 0 | 12 h × 20 = 240 | 240 HKD | Pass |
| 27 | WDB2 (Mon 10:00) | 300 | (12 − 2) × 20 = 200 | 200 HKD | Pass |
| 28 | WDC3 (Mon 10:00) | 299.99 | No discount, 240 | 240 HKD | Pass |
| 29 | EVA1 (Mon 17:00) | 300 | (5 − 4) × 20 = 20 | 20 HKD | Pass |
| 30 | EVB2 (Mon 17:00) | 0 | 5 × 20 = 100 | 100 HKD | Pass |
| 31 | WEA1 (Sat 10:00) | 300 | Not enough on weekend, 60 × 24 = 1440 | 1440 HKD | Pass |
| 32 | WEB2 (Sat 10:00) | 400 | (60 − 2) × 24 = 1392 | 1392 HKD | Pass |
| 33 | Exit a parked car | `abc` | Exit cancelled | "Invalid purchase amount. Exit cancelled." | Pass |
| 34 | Same car | `-5` | Exit cancelled | "Invalid purchase amount. Exit cancelled." | Pass |
| 35 | Same car | `0` | Car is still there and exits normally | 1 hour, 20 HKD, 10 spaces left | Pass |
| 36 | Exit `ZZ999` | – | Rejected before asking for purchase | "Vehicle has not entered..." | Pass |
| 37 | Entry with plate `0` (typed by accident) | – | Rejected | Accepted as a car called "0" | Fail |

### Re-testing after the bug fixes (main, commit 6754010)

| # | What we did (input) | Expected | Actual | Result |
|---|---------------------|----------|--------|--------|
| 38 | `make clean && make` | Builds without errors | Built with 0 errors and 0 warnings | Pass |
| 39 | Entry `EF 99`, quit, start again, admin view | Shows "EF 99" | Shows "EF 99" with the correct entry hour; saved in the file as `EF_99` | Pass |
| 40 | Exit `EF 99` after the restart | Normal exit and fee | Exited normally with the normal fee | Pass |
| 41 | Car with a space in the queue and in the exit log, then restart | Both come back with the space | "AB 12" back in the queue, "EF 99" back in the exit log | Pass |
| 42 | Start with the old `parking_data.txt` from the repo | Loads as before | All 4 cars loaded | Pass |
| 43 | Entry `0` and `1234` | Rejected | "Invalid HK plate format." | Pass |
| 44 | Entry `AB1234`, `cd5678`, `EF 99` | Still accepted | All accepted | Pass |
| 45 | Main menu `abc`, admin menu `9` | Message stays until 0 is pressed | "Invalid choice..." stays on screen with "Press 0 to return to menu" | Pass |
| 46 | Ctrl+D right after an invalid choice | Exits and saves | "Input closed. Exiting program." | Pass |

## 3. Boundary conditions, invalid inputs and file persistency

**Boundary conditions.** We filled the car park to exactly 10 cars and then added an
11th, which correctly went into the queue (tests 9–10), and we cancelled the last car in
the queue and then tried again on the empty queue (test 14). For fees we checked the
rounding (8 minutes was charged as 1 hour, 11 h 53 min as 12 hours) and the discount
limits right at the edge: 299.99 vs 300 HKD on a weekday and 300 vs 400 HKD on a weekend
(tests 27, 28, 31, 32). We also used cars that came in at exactly 17:00 to check the
evening rule (test 29). For plates we tried one that is too long (9 characters) and one
with five of the same letter in a row (test 7). Both were rejected.

**Invalid inputs.** We typed letters and wrong numbers into all three menus (tests 3, 20
and in the user menu), invalid plates with banned letters, banned "VV" and symbols (test
7), duplicate plates (tests 6, 11), exits and cancels for cars that don't exist (tests
13, 14, 36), a wrong admin password (test 16), and invalid purchase amounts (tests 33,
34). The program never crashed and always rejected the bad input, but in the main and
admin menus the error message disappeared before you could read it. A digits-only plate
like "0" was also accepted when it shouldn't be (test 37). Both problems were fixed and
re-tested (tests 43–45). Lower-case plates are
correctly turned into upper case (test 5), and pressing Ctrl+D exits cleanly (test 25).

**File persistency.** We checked loading by starting with cars already in the save file
(test 2) and by exiting a car that had been saved since Saturday, which was charged
correctly from its saved entry time (test 15). For the discount tests we edited the save
file by hand and all 7 cars loaded with the right times. We checked saving by quitting
and looking at `parking_data.txt` directly (test 21), and by restarting the program and
comparing the admin view with what we had before (test 22). Everything was kept, except
for the plate with a space: `EF 99` is written to the file as `P EF 99 2026 11 30 21 33`,
so when the file is read back, "EF" becomes the plate and all the numbers after it shift
by one. After the restart the car showed entry hour 30, could not exit with its real
plate, and exiting as "EF" gave a fee of about 308 million HKD (tests 22–24). After the
fix, spaces in a plate are saved as `_` and turned back into spaces when loading, and the
plate comes back correctly for parked cars, the queue and the exit log (tests 39–42).

## 4. Problems found

Fixed after testing (re-tested in tests 38–46):

1. Plates with a space got corrupted after a restart (tests 22–24). This was the most
   serious problem. Fixed in `Persistence.cpp` (commit `4b8f7a8`).
2. Digits-only plates such as "0" were accepted (test 37). Fixed in `PlateValidator.cpp`
   (commit `e50986b`).
3. "Invalid choice" disappeared straight away in the main menu and the admin menu, so
   the user got no feedback (tests 3, 20). Fixed in `main.cpp` and `AdminMenu.cpp`
   (commit `6754010`).

Still open (small, did not affect the results):

4. Very large fees are shown as "3.08406e+08" instead of a normal number (test 24).
   After fix 1 such fees should not happen in normal use.
5. `make clean` creates a stray file called `nul` on Linux, because `2>nul` only works
   on Windows. (`Makefile`)
6. In the admin exit log the headings don't line up with the data. (`AdminMenu.cpp`)
7. The main menu prints "Please enter your choice:" before the car picture, so the
   cursor ends up below it. (`main.cpp`)

We also noticed that a car leaving in the same minute it arrived is charged 0 hours and
0 HKD. We left this as it is. We did not test a valid plate of exactly 8 characters or a
car arriving at 16:59 (just before the evening rule).
