**Context & Objective:**
During the integration phase of our parking lot management system, we needed to verify whether the "Purchase Amount (消費金額) Discount" feature was fully functional. We used AI as a code reviewer to trace the data flow from the user interface to the fee calculation logic.

**How AI Was Used:**

Logic Verification: We asked AI to check the arithmetic implementation inside FeeCalculator.cpp. AI verified that the tiered discount logic (300 HKD weekday / 400 HKD weekend) was mathematically correct, including boundary conditions (e.g., spending exactly 300 HKD triggers the discount, while 299.99 does not).

Data-Flow Analysis & Bug Discovery: We prompted the AI to check the entire repository to see if the feature was actually reachable. The AI traced the data path and discovered a critical missing link: UserMenu::handleExit() was only passing plate and when to lot.exitVehicle(), completely omitting the purchase amount.

Impact Analysis: The AI identified that because UserMenu defaults the purchase amount to 0.0, the discount rules in FeeCalculator were effectively dead code. A user who spent 1000 HKD would pay the exact same fee as someone who spent 0 HKD. The AI also flagged that the purchase data was missing from Persistence.cpp (not saved to the file) and AdminMenu.cpp (not displayed).

**Conclusion & Fix Implemented:**
The AI successfully pinpointed that the issue was isolated to UserMenu.cpp. Based on this diagnosis, we implemented the fix by adding an input prompt in handleExit() to read the purchase amount, updating the ExitRecord struct to store it, and passing it as the third argument to exitVehicle(). We also updated the persistence and display modules accordingly, ensuring the discount feature is now fully end-to-end functional and auditable.

**The following is the AI ​​chat history：**

User input:
we don't have a 消費金額 system though it has been written in feecalculator part, could you help verified it (bug fixing checking):
AI:
## Verification result

*The 消費金額 logic is implemented and correct — but the system around it doesn't exist, so at runtime the amount is always 0 and the discount never fires.*

### 1. Where the amount lives today

| File | Role | Evidence |
|---|---|---|
| Constants.h | thresholds | MINIMUM_PURCHASE_WEEKDAY = 300, MINIMUM_PURCHASE_WEEKEND = 400 |
| FeeCalculator.cpp | the rule | calculateAmount(Scenario s, double purchase), 4 use sites (weekday, weekday-evening, weekend) |
| ParkingLot.h/.cpp | transport | exitVehicle(..., double purchase = 0.0) → calculateAmount(scenario, purchase) |
| tests/test_parkinglot.cpp | proof it works | 6 assertions with 300/400 |
| README.txt | documentation | says the prompt is not wired |

### 2. Where it is missing

| Missing piece | Evidence |
|---|---|
| *No input* | grep purchase src/UserMenu.cpp → 0 hits; only lot.exitVehicle(plate, when); (line 143, *two* arguments) |
| *No storage* | ExitRecord has licensePlate / entryTime / exitTime / fee only — no purchase field |
| *No persistence* | Persistence.cpp writes E <plate> <times…> <fee> — the receipt amount is not saved |
| *No display* | AdminMenu.cpp shows plate, entry, exit, duration, fee — no purchase column |

So the data path is: menu → exitVehicle(plate, when) → default purchase = 0.0 → calculateAmount(..., 0.0). Three of the four discount branches are dead code in the running program.

### 3. Proof of the impact

I re-implemented calculateAmount line-for-line and fed it the real constants:


weekday 10:00, 3h    0->60  299->60  300->20  1000->20
weekday 18:00, 3h    0->60  299->60  300->0   1000->0
weekend 10:00, 2h    0->48  399->48  400->0   1000->0
weekday 10:00, 8h    0->160 300->120


The rule itself is sound: the threshold is a cliff (299 earns nothing, 300 earns the free hours), 2 free hours on a weekday, 4 for an evening entry (18:00+), 2 at the weekend, and the stay is rounded up to whole hours before the discount.

But since UserMenu sends nothing:


weekday 10:00, 3h    fee = 60 HKD no matter what the driver spent
weekday 18:00, 3h    fee = 60 HKD no matter what the driver spent
weekend 10:00, 2h    fee = 48 HKD no matter what the driver spent


A driver who spends 1000 HKD pays exactly the same as one who spends nothing.

### 4. One dead constant

constexpr int HOUR = 60; in Constants.h is never referenced — calculateDuration divides by 3600.0 directly. Harmless, but it looks like a leftover (minutes-per-hour?) and a marker may ask about it.

### 5. What it takes to make it a real system (~15 lines)

1. *Input* — in UserMenu::handleExit(), ask for the amount after the plate and pass it:
   cpp
   double purchase = readAmount("Enter purchase amount in HKD (0 if none): ");
   ExitResult r = lot.exitVehicle(plate, when, purchase);
   
2. *Store* — add double purchase{0.0}; to ExitRecord; set it in ParkingLot::exitVehicle.
3. *Persist* — append it as the last field of the E line (and default to 0 when reading old files).
4. *Show* — add a "Purchase" column to the admin exit log, so the discount is visible in the demo.

Steps 1 alone makes the feature demonstrable; 2–4 make it auditable and keep the fee explainable after reloading.

Want me to implement step 1 now, and 2–4 as well?

User input:
shortly speaking is it the issue due to Usermenu? Quickly check the repo to see if the issue is fixed, if not, please report to me that "The usermenu is still in issue"
Output:
*Yes — it is purely UserMenu.* FeeCalculator computes the discount, ParkingLot::exitVehicle(plate, now, purchase) accepts the amount, ExitResult returns it — the only missing link is the input, and that lives in UserMenu::handleExit().

## Repo check (just now)

Latest commit: edcecfb — "Merge pull request #5 … parking lot purchase feature update" (29 Nov, 10:42 HKT), made of bc72de9 "Update ParkingLot.h — Purchase feature update" and 4aec343 "Update ParkingLot.cpp".

So they added the purchase parameter to *ParkingLot only*:

cpp
ExitResult exitVehicle(const std::string &plate, const DateTime &now,
                       double purchase = 0.0);     // now in the repo
double purchase{0.0};                              // ExitResult field


src/UserMenu.cpp is *unchanged* (same blob as before). handleExit() still reads a plate, prints the system time, and calls:

cpp
ExitResult r = lot.exitVehicle(plate, when);       // 2 arguments → default 0.0


There is no purchase string anywhere in that file, and no prompt.

## *The usermenu is still in issue*

The discount remains unreachable in the running program: every exit passes 0.0, so a 3-hour weekday stay costs 60 HKD whether the driver spent 0 or 1000 HKD.

The fix is one block in UserMenu::handleExit() (ask for the amount, pass it as the third argument) — say the word and I'll apply it to our Submit copy, or you can patch the repo directly.

User input:
could you make a one sentence conclusion on the issue to be fixed
AI:
*One sentence:* UserMenu::handleExit() never asks for the 消費金額 and calls exitVehicle(plate, when) with only two arguments, so every fee is charged with purchase = 0.0 and the 300/400 HKD free-hour rules in FeeCalculator can never fire — the class is ready, only the menu input is missing.

Want me to add that prompt (and pass the amount through) in Submit?

Another bug checking:
User input:
check the repo feecalculator.cpp to see if purchase feature is implement correctly
AI:
## Verdict: the arithmetic is correct — the feature is still unreachable

The repo's src/FeeCalculator.cpp is byte-for-byte the same as ours, and both read their thresholds from Constants.h. The purchase logic itself is sound.

### Verified behaviour (re-implemented line-for-line and exercised)


weekday, day entry, 3h:   0 -> 60    299.99 -> 60    300.0 -> 20    300.01 -> 20
weekend, 2h:              399.99 -> 48               400.0 -> 0
weekday day, 300 HKD:     1h -> 0     2h -> 0        3h -> 20
weekend evening (19:00), 400 HKD, 3h -> 24   (no 4-hour evening tier)
duration 0 -> 0        duration 0 + receipt -> 0


That matches the stated policy exactly: the threshold is a cliff (299.99 earns nothing, 300.00 earns the discount), the free hours are subtracted as whole hours after the stay is rounded *up*, and the result is clamped so it can never go negative. Negative or zero durations are clamped in calculateDuration, so no negative fee can escape.

### What is correct

- Threshold constants are applied to the right tiers: 300 weekday / 400 weekend.
- MINIMUM_PURCHASE_WEEKDAY is used for *both* weekday branches (day and evening), only the free-hour count changes (2 vs 4) — consistent.
- pur - freeHours <= 0 → 0, so a 1-hour stay with a 300 HKD receipt is genuinely free.
- No discount without a receipt: the else branch charges every started hour.

### Three things worth flagging

1. *Blocker (not in this file):* nothing passes a non-zero purchase. UserMenu::handleExit() still calls exitVehicle(plate, when), so at runtime the amount is always 0.0 and all the branches above are dead code. Correct code, unreachable feature.
2. *Policy gap:* isEvening is computed but ignored in the weekend branch, so a Saturday 19:00 entry gets 2 free hours, not 4 (3h + 400 HKD → 24, not 0). That may be intentional — but it should be a documented decision, because the outline-style description "4 free hours in the evening" reads as if it applied every day.
3. *Cosmetic:* constexpr int HOUR = 60; in Constants.h is never referenced (calculateDuration divides by 3600.0), and the three branches are near-duplicates that could be a single (freeHours, rate) pair. Neither is a bug.

### One-line conclusion

calculateAmount() implements the 消費金額 discount correctly — including the exact-threshold and short-stay edge cases — but the feature remains inert until UserMenu collects the amount and passes it to exitVehicle().

---

**Context & Objective:**
As our project grew in complexity, we needed to organize our files cleanly and manage the data flow between the User Interface (UI) and the core logic. We utilized AI to help us design a modular directory structure, map out module dependencies, and implement a safe data-view mechanism to prevent UI layers from directly manipulating the core data structures.

**How AI Was Used:**

Directory Structure & Dependency Mapping:
We asked the AI to help us refactor our code into a professional project structure, resulting in the separation of include/ (header files), src/ (implementation files), and data/ (persistence storage). The AI helped us map out the exact dependency tree. For example, it clarified that main.cpp should act as the entry point linking AdminMenu, UserMenu, and Persistence, while core modules like ParkingLot only depend on logic components like ExitLog, TimeUtils, and FeeCalculator. This ensures a low-coupling architecture.

Encapsulation via Snapshot Pattern:
Our ParkingLot class internally stores vehicles using complex data structures like std::vector<std::unique_ptr<Vehicle>> and std::deque. We consulted the AI on how to safely display this data in the UI without exposing the underlying pointers or risking iterator invalidation. The AI guided us to implement a Snapshot Mechanism. Instead of passing the raw containers to UserMenu or AdminMenu, we created methods like getParkedSnapshot() and getWaitingSnapshot(). These functions convert the internal Vehicle objects into safe, lightweight VehicleInfo structs (and similarly return ExitRecord for the exit log), which are then passed to the UI for table printing.

Separation of Concerns:
The AI helped us ensure that UserMenu and AdminMenu act strictly as presentation layers. They request data via snapshots and call high-level methods like enterVehicle() or exitVehicle(), completely de

**The following is the AI ​​chat history：**

parking-system/
├── Makefile
├── README.md
├── main.cpp
├── include/
│   ├── Constants.h
│   ├── Vehicle.h
│   ├── PlateValidator.h
│   ├── TimeUtils.h
│   ├── FeeCalculator.h
│   ├── ExitRecord.h
│   ├── ExitLog.h
│   ├── ParkingLot.h
│   ├── Persistence.h
│   ├── AdminAuth.h
│   ├── AdminMenu.h
│   └── UserMenu.h
├── src/
│   ├── Vehicle.cpp
│   ├── PlateValidator.cpp
│   ├── TimeUtils.cpp
│   ├── FeeCalculator.cpp
│   ├── ExitLog.cpp
│   ├── ParkingLot.cpp
│   ├── Persistence.cpp
│   ├── AdminAuth.cpp
│   ├── AdminMenu.cpp
│   └── UserMenu.cpp
└── data/
    ├── parked_vehicles.txt
    ├── waiting_queue.txt
    └── exit_log.txt
main.cpp
 ├── AdminMenu ──> AdminAuth
 │        └────> ParkingLot ──> ExitLog / Vehicle / TimeUtils / FeeCalculator
 ├── UserMenu ───────────────> ParkingLot
 │        └────> PlateValidator
 └── Persistence ────────────> ParkingLot / Vehicle / ExitRecord
UserMenu / AdminMenu
   │
   │  ① 调 lot.getParkedSnapshot()        → 拿到 vector<VehicleInfo>
   │  ② 调 lot.getWaitingSnapshot()       → 拿到 vector<VehicleInfo>
   │  ③ 调 lot.getExitLog().sortedByExitTime() → 拿到 vector<ExitRecord>
   ↓
打印表格 / 显示状态

而 ParkingLot 内部：
   parkedVehicles : vector<unique_ptr<Vehicle>>   ← 真正存储
   waitingQueue   : deque<unique_ptr<Vehicle>>    ← 真正存储
   ↑
   getXxxSnapshot() 把 Vehicle 转成 VehicleInfo 再交出去

---

**Context & Objective:**
Our project requires accurate time calculations to determine parking durations, calculate fees, and apply weekday/weekend discount rules. We consulted AI to evaluate the best time-handling approaches in C++, specifically comparing the legacy C-style <ctime> library with the modern <chrono> library, and to ensure our implementation was both robust and compatible with the course's compilation environment.

**How AI Was Used:**

Library Evaluation & Selection:
We asked the AI to compare <ctime> and <chrono>. It explained that while C++20 introduces powerful calendar types (e.g., year_month_day) and time zone features, relying on them poses a significant compilation risk because the course server enforces the C++11 standard (-std=c++11). Therefore, we decided to base our core time logic on the C-style <ctime> library, using std::time_t, std::tm, std::mktime, and std::difftime. For UI delays (splash screens), we safely used the C++11 <chrono> feature std::this_thread::sleep_for.

Trap Identification & Bug Prevention:
The AI helped us identify critical pitfalls in <ctime>. For instance, it reminded us that tm_year counts from 1900 and tm_mon starts at 0. More importantly, it pointed out that std::localtime is not thread-safe and returns a pointer to shared static storage, advising us to use localtime_s on Windows and localtime_r on Linux. We also learned to explicitly set tm_isdst = -1 to let mktime automatically handle daylight saving time when building our custom DateTime struct.

Edge Case Analysis (Daylight Saving Time):
We asked the AI to analyze the scenario where a stay crosses a daylight-saving time change. The AI confirmed that because our project is based in Hong Kong (which does not observe daylight saving time), using mktime and difftime will yield exact results. However, it warned us that if the same code ran in a time zone that observes DST, a stay crossing the change would result in a 1-hour offset due to the clock jumping forward or backward, which would slightly skew the std::difftime calculation.

**The following is the AI ​​chat history：**
User input:
Does C++ have built-in libraries for time and dates operations?

AI：
C++ has two built-in ways to work with time and dates. Both are in the standard library, so you need no extra packages.
## 1. `<ctime>`: the C-style tools
This is what your project uses in `TimeUtils.cpp` and `FeeCalculator.cpp`.

| Tool | Purpose |
|---|---|
| `std::time_t` | A moment in time, as seconds since 1970 |
| `std::tm` | A calendar date and time broken into fields (`tm_year`, `tm_mon`, `tm_mday`, `tm_hour`, ...) |
| `std::time(nullptr)` | The current time |
| `std::localtime` | Converts `time_t` to a `tm` in the local time zone |
| `std::mktime` | Converts a `tm` to `time_t`, and also fills in `tm_wday` (the weekday) |
| `std::difftime` | The difference between two `time_t` values, in seconds |
| `std::strftime` | Formats a `tm` as text |

Traps to know:
- `tm_year` counts from 1900, and `tm_mon` starts at 0.
- `mktime` interprets the fields in the local time zone and normalises bad dates, so 31/02 quietly becomes 3 March.
- `localtime` returns a pointer to shared static storage, so it isn't thread-safe. On Linux the safe version is `localtime_r`. On Windows it is `localtime_s`.
- Set `tm_isdst = -1` when you build a `tm` by hand, so the library works out daylight saving itself. You already do this.

## 2. `<chrono>`: the modern C++ tools

| Standard | What you get |
|---|---|
| C++11 | `std::chrono::system_clock`, `steady_clock`, `duration`, `time_point` |
| C++20 | Calendar types (`year_month_day`, `weekday`), time zones (`zoned_time`), and formatting |

Example of the C++11 part:
```cpp
auto start = std::chrono::steady_clock::now();
// ... work ...
auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::steady_clock::now() - start).count();
```
Your `main.cpp` already uses `std::this_thread::sleep_for(std::chrono::seconds(...))` for the splash screens.

## What it means for your project
- **The C++20 calendar and time zone features won't help you.** The spec's baseline is `g++ -pedantic-errors -std=c++11`. C++20 calendar types need GCC 11 or newer, and time zones need GCC 13 or newer. The CS Academy server's version isn't specified, so relying on them is a compile risk you don't need.
- **Your approach is the right one for this setting.** `mktime` plus `difftime` plus `ceil` gives you hours, and `mktime` fills in the weekday for the Monday-to-Friday rule. It works the same on Windows and Linux.

**Check yourself:** `calculateDuration` builds both times with `mktime`, which uses the machine's local time zone. Why does a daylight-saving change in a stay's time zone not alter your answer in Hong Kong, and what would go wrong if the same code ran in a time zone that observes daylight saving and a stay crossed the change?

---

**Context & Objective:**
Our parking system must accurately calculate the duration of a vehicle's stay to determine the parking fee. Because a vehicle's stay can cross midnight, month ends, or even year ends, we cannot simply subtract the hours and minutes. We consulted AI to design a robust algorithm for calculating elapsed time and correctly rounding it up to billable hours.

**How AI Was Used:**

Algorithm Selection:
We asked the AI for the best way to calculate the difference between two custom DateTime objects. It advised us to convert both timestamps into std::time_t (seconds since 1970) using std::mktime, and then subtract them using std::difftime. This approach completely eliminates the complex edge cases of manual calendar math when a stay crosses day or month boundaries.

Precision & Billing Rounding:
The AI pointed out a critical bug: integer division truncates (e.g., 11400 / 3600 yields 3 instead of 3.17). To match our billing policy (where any started hour is charged), we learned to cast the seconds to a double and apply std::ceil(seconds / 3600.0). This ensures a 3-hour and 10-minute stay is correctly billed as 4 hours.

Edge Case & Error Handling:
We also analyzed potential pitfalls. The AI reminded us that the order of arguments in std::difftime matters, and we implemented a safety check to clamp negative durations to 0 (in case of system clock anomalies). It also warned us that std::mktime automatically normalizes invalid dates (e.g., February 31st becomes March 3rd), so we ensured our DateTime inputs are always valid.

**The following is the AI ​​chat history：**
User input:
How to find the difference between two time?

AI：
Convert both times to a single number, seconds since 1970, and subtract. You can't subtract hours and minutes directly, because a stay can cross midnight, month ends and year ends.

## With `<ctime>` (what your project does)
```cpp
#include <ctime>
#include <cmath>

std::time_t toTimeT(int y, int mo, int d, int h, int mi) {
    std::tm t = {};              // zero every field first
    t.tm_year = y - 1900;        // years count from 1900
    t.tm_mon  = mo - 1;          // months count from 0
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min  = mi;
    t.tm_isdst = -1;             // let the library decide daylight saving
    return std::mktime(&t);
}

std::time_t in  = toTimeT(2026, 11, 23, 14,  0);
std::time_t out = toTimeT(2026, 11, 23, 17, 10);

double seconds = std::difftime(out, in);          // 11400
long   minutes = static_cast<long>(seconds / 60); // 190
int    billed  = static_cast<int>(std::ceil(seconds / 3600.0)); // 4 (3h10m rounds up)
```

## With `<chrono>` (C++11)
Use this when you have `time_point` values, such as from `system_clock::now()`:
```cpp
auto diff = t2 - t1;   // a duration
auto mins = std::chrono::duration_cast<std::chrono::minutes>(diff).count();
```

## Things that go wrong
- **Integer division truncates.** `11400 / 3600` gives 3, not 3.17. That's why you use `ceil` with a `double`. With integers only, the trick is `(seconds + 3599) / 3600`.
- **Order matters.** `difftime(end, start)` is positive, and swapping the arguments makes it negative. Your `calculateDuration` clamps negative stays to 0.
- **`difftime` returns a `double`.** Don't store it in an `int` without casting.
- **`mktime` rolls bad dates forward.** A date of 31/02 silently becomes 3 March, so validate dates before converting if you need strictness.

**Check yourself:** for an entry at 14:00 and an exit at 17:00 exactly, what does `ceil(seconds / 3600.0)` give, and what would it give for 17:00:01? Is that the billing behaviour you want?

---

**Context & Objective:**
Before finalizing our parking system, we needed to rigorously verify the core logic—specifically time calculation, license plate validation, and fee computation. Since these components handle many boundary conditions (e.g., exact hour rounding, discount thresholds, and weekday/weekend transitions), we utilized AI to generate a comprehensive set of unit tests and to audit our logic against potential edge cases.

**How AI Was Used:**

Automated Test Suite Generation:
We asked the AI to write a dedicated test.cpp file to test our modules (TimeUtils, PlateValidator, FeeCalculator, Vehicle) in isolation. The AI provided a test harness with hand-traced expected values, covering complex edge cases such as a 3h10m stay rounding up to 4 billable hours, minimum purchase thresholds (e.g., spending exactly 300 HKD vs. 299.99 HKD), and multiple invalid license plate formats (e.g., double spaces, reserved letters like 'I', 'O', 'Q').

Isolated Compilation Setup:
To prevent linking errors from incomplete modules, the AI provided a specific g++ compilation command that explicitly listed only the required source files (src/TimeUtils.cpp, src/PlateValidator.cpp, etc.) instead of using wildcards, ensuring our test environment was clean and reliable.

Specification Auditing & Gap Analysis:
Beyond just writing tests, the AI acted as an auditor by flagging two critical concerns. First, it warned us that our hardcoded fee rates and free-hour constants needed to be strictly verified against the official assignment specification, as a wrong constant would cause tests to pass while the program failed grading. Second, it identified a "known gap" in our logic: reserved HK license plates (like "AM", "F", "LC") were not being rejected by our validator, and cross-day stays (e.g., Friday 23:00 to Saturday 01:00) were being billed entirely at the weekday rate based on the entry time.

**The following is the AI ​​chat history：**
User input:
how should I test it with a test.cpp?

AI:
Put `test.cpp` in the project root, next to `main.cpp`. It's a throwaway, so don't `git add` it. Copy the code below. Every expected value is hand-traced from the rules in your code.

## `test.cpp`

```cpp
#include <iostream>
#include <string>
#include "TimeUtils.h"
#include "PlateValidator.h"
#include "FeeCalculator.h"
#include "Vehicle.h"

static int failures = 0;

template <typename T>
void check(const std::string &name, const T &got, const T &expected) {
    if (got == expected) std::cout << "[ ok ] " << name << "\n";
    else { ++failures;
           std::cout << "[FAIL] " << name << ": got " << got
                     << ", expected " << expected << "\n"; }
}

// fee for a stay: (entry date, entry HHMM, exit date, exit HHMM, purchase)
static int fee(const char *d1, const char *t1, const char *d2, const char *t2, double p) {
    return calculateAmount(calculateDuration(parseDateTime(d1, t1), parseDateTime(d2, t2)), p);
}

int main() {
    // ---------- TimeUtils ----------
    DateTime a = parseDateTime("23/11/2026", "0930");
    check("parse day",    a.day, 23);   check("parse month", a.month, 11);
    check("parse year",   a.year, 2026);
    check("parse hour",   a.hour, 9);   check("parse minute", a.minute, 30);
    check("weekday Mon 23/11/2026", getWeekday(parseDateTime("23/11/2026","1200")), 1);
    check("weekday Sat 28/11/2026", getWeekday(parseDateTime("28/11/2026","1200")), 6);
    check("weekday Sun 29/11/2026", getWeekday(parseDateTime("29/11/2026","1200")), 0);
    check("toTimeT 1 hour apart",
          (long long)(toTimeT(parseDateTime("23/11/2026","1500")) -
                      toTimeT(parseDateTime("23/11/2026","1400"))), 3600LL);

    // ---------- PlateValidator: should be accepted ----------
    check("ok  AB1234",   validate_plate("AB1234"),   true);
    check("ok  AB 1234",  validate_plate("AB 1234"),  true);
    check("ok  AB 12345 (8 chars)", validate_plate("AB 12345"), true);
    check("ok  1111 (four identical)", validate_plate("1111"), true);
    check("ok  V1V",      validate_plate("V1V"),      true);
    // ---------- PlateValidator: should be rejected ----------
    check("bad empty",           validate_plate(""),          false);
    check("bad 9 chars",         validate_plate("AB 123456"), false);
    check("bad leading blank",   validate_plate(" AB1"),      false);
    check("bad trailing blank",  validate_plate("AB1 "),      false);
    check("bad double blank",    validate_plate("AB  1"),     false);
    check("bad VV",              validate_plate("VV1"),       false);
    check("bad I",               validate_plate("AI1"),       false);
    check("bad O",               validate_plate("AO1"),       false);
    check("bad Q",               validate_plate("AQ1"),       false);
    check("bad 11111 (five identical)", validate_plate("11111"), false);
    check("bad symbol",          validate_plate("AB-1"),      false);
    check("bad lowercase (raw)", validate_plate("ab1"),       false);
    check("normalize ab 1",      normalize_plate("ab 1"), std::string("AB 1"));

    // ---------- FeeCalculator ----------
    // Monday 14:00 -> 17:10 = 3h10 -> 4 billable hours, not evening
    check("duration 3h10",       calculateDuration(parseDateTime("23/11/2026","1400"),
                                                   parseDateTime("23/11/2026","1710")).duration, 4);
    check("Mon, no purchase",    fee("23/11/2026","1400","23/11/2026","1710",   0), 80);   // 4*20
    check("Mon, purchase 300",   fee("23/11/2026","1400","23/11/2026","1710", 300), 40);   // (4-2)*20
    check("Mon, purchase 299.99",fee("23/11/2026","1400","23/11/2026","1710",299.99), 80); // just below
    check("Mon exactly 2h free", fee("23/11/2026","1400","23/11/2026","1600", 300),  0);
    check("Mon 2h01 -> 3h",      fee("23/11/2026","1400","23/11/2026","1601", 300), 20);   // (3-2)*20
    check("Mon evening free 4h", fee("23/11/2026","1800","23/11/2026","2110", 300),  0);   // 4h -> 4-4
    check("16:59 not evening",   fee("23/11/2026","1659","23/11/2026","2109", 300), 60);   // 5h, (5-2)*20
    check("17:00 is evening",    fee("23/11/2026","1700","23/11/2026","2110", 300), 20);   // 5h, (5-4)*20
    check("Sat, purchase 400",   fee("28/11/2026","1000","28/11/2026","1500", 400), 72);   // (5-2)*24
    check("Sat, purchase 399",   fee("28/11/2026","1000","28/11/2026","1500", 399),120);   // 5*24
    check("Sun 30 min",          fee("29/11/2026","1000","29/11/2026","1030",   0), 24);   // 1h*24
    check("exit before entry",   fee("23/11/2026","1400","23/11/2026","1300",   0),  0);
    check("zero-length stay",    fee("23/11/2026","1400","23/11/2026","1400",   0),  0);
    check("Fri 23:00 -> Sat 01:00 (weekday by entry)",
                                 fee("27/11/2026","2300","28/11/2026","0100",   0), 40);   // 2h*20

    // ---------- Vehicle ----------
    Vehicle v;
    DateTime in = parseDateTime("23/11/2026", "1400");
    check("makeVehicle valid",   makeVehicle("ab 1234", in, v), true);
    check("plate normalised",    v.plate, std::string("AB 1234"));
    check("entry stored",        v.EntryTime.hour, 14);
    check("exit zeroed",         v.ExitTime.year, 0);

    Vehicle w; w.plate = "UNCHANGED";
    check("makeVehicle invalid", makeVehicle("vv1", in, w), false);
    check("out untouched",       w.plate, std::string("UNCHANGED"));

    std::cout << "\n" << (failures ? "FAILURES: " : "All passed. ") << failures << "\n";
    return failures != 0;
}
```

## Build and run (PowerShell, from the project root)

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude test.cpp src/TimeUtils.cpp src/PlateValidator.cpp src/FeeCalculator.cpp src/Vehicle.cpp -o test.exe
.\test.exe
```

List the `.cpp` files by name rather than `src/*.cpp`. The other source files are empty or incomplete and would break the link.

## Reading a failure

1. Read the `got` and `expected` values.
2. Re-trace that case by hand through the code.
3. Decide whether the code or your expectation is wrong. Don't just edit the expected value until it passes.

## Two caveats

- **My expected fees follow the rates and free hours in your constants** (20 and 24 per hour, free 2, 4 or 2 hours, thresholds 300 and 400). I couldn't find the fee rules in the spec PDF, which only mentions "hourly fees" generically. Check those numbers against your assignment or group document. If a constant is wrong, the tests will pass and the program will still be wrong.
- **Known gap, deliberately not tested:** `validate_plate("A")` returns `true`, but your header comment says `A`, `AM`, `F`, `LC` and `ZG` are reserved. Decide whether to enforce that, then add a test either way.

**Challenge:** the "Fri 23:00 → Sat 01:00" case charges the weekday rate for the whole stay, because only the entry time is checked. Is that what your spec says? If the spec says otherwise, how would `Scenario` have to change?
