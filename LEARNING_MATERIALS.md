**Knowledge Point 1: std::unique_ptr (Exclusive Smart Pointer) and std::move (Move Semantics)**

How it is used in our code:
std::unique_ptr: In ParkingLot.cpp, we used std::vector<std::unique_ptr<Vehicle>> parkedVehicles_;. Instead of using raw pointers with new and delete, we used smart pointers to manage the lifecycle of vehicle objects. When a vector element is removed via erase, the unique_ptr automatically releases the memory, fundamentally eliminating memory leaks.
std::move: In ExitLog.cpp and ParkingLot.cpp, when we needed to transfer a unique_ptr from waitingQueue_ to another container or create a snapshot, since unique_ptr cannot be copied, we used std::move to "move" the resource ownership, avoiding the overhead of deep copying.

Reference Material:https://en.cppreference.com/cpp/memory/unique_ptr

**Knowledge Point 2: std::stack (Stack Container Adapter)**

How it is used in our code: 
In ExitLog.cpp, we used std::stack<ExitRecord> records_;. Exit logs naturally follow a Last-In-First-Out (LIFO) logic. We used std::stack to store records and utilized push and top to manage recent exit events, rather than manually simulating stack behavior using a vector or list.

**Knowledge Point 3: std::sort and operator< Overloading**

How it is used in our code: 
In ExitLog.cpp, we called std::sort(records.begin(), records.end());. The standard std::sort needs to know how to compare two ExitRecord objects. This means we overloaded the < operator inside the ExitRecord struct (or class) to tell the compiler the rule: "sort in ascending order by exit time".

**Knowledge Point 4: std::istringstream (Input String Stream)**

How it is used in our code:
In Persistence.cpp, to read the save file, we used std::istringstream iss(line); iss >> kind >> plate;. Instead of using C-style sscanf, we wrapped the entire line of string into an input stream. This allows us to use the >> operator to automatically extract different data types separated by spaces, just like cin, providing both type safety and a uniform syntax.

Reference Material: https://en.cppreference.com/cpp/container/stack, https://en.cppreference.com/cpp/algorithm/sort, https://en.cppreference.com/cpp/io/basic_istringstream

**Knowledge Point 5: auto Keyword and Range-based for Loop**

How it is used in our code: 
In AdminMenu.cpp, we used for (const auto &info : parked). The auto keyword allows the compiler to deduce the type of info (VehicleInfo), avoiding verbose type declarations. const & means iterating by read-only reference, avoiding the overhead of copying each element. This is much safer and cleaner than the traditional for(int i=0; i<size; i++).

Reference Material: https://learn.microsoft.com/en-us/cpp/cpp/range-based-for-statement-cpp?view=msvc-170

**Knowledge Point 6: try-catch Exception Handling**

How it is used in our code: 
In AdminMenu.cpp, we used try { ... } catch (...) { ... } to catch exceptions. std::stoi throws an exception when it encounters non-numeric input (e.g., the letters "abc"). We caught this exception and returned an error code MENU_INVALID instead of letting the program crash. In basic courses, using scanf with the wrong type usually just yields incorrect results and does not trigger an exception mechanism.

**Knowledge Point 7: Anonymous Namespace**

How it is used in our code: 
In the namespace { ... } at the top of AdminMenu.cpp and UserMenu.cpp, we defined helper functions (such as clearScreen() and waitForReturn()). This gives them internal linkage, meaning these functions are only visible within the current .cpp file, and other files cannot call them. This effectively prevents function name collisions in large projects and is a more modern and thorough encapsulation method than C's static.

Reference Material: https://www.learncpp.com/cpp-tutorial/unnamed-and-inline-namespaces/

**Knowledge Point 8: const Member Functions**

How it is used in our code: 
In ParkingLot.cpp, we wrote int ParkingLot::capacity() const. The const at the end of the function declaration is a promise: this member function will not modify any member variables of the class. This allows us to call these read-only functions even when holding a const ParkingLot& reference, which is a core mechanism in C++ for achieving "logical constness" and ensuring interface safety.

Reference Material: https://www.learncpp.com/cpp-tutorial/const-class-objects-and-const-member-functions/

**Knowledge Point 9: <ctime> Time Handling**

How it is used in our code: 
In TimeUtils.cpp and Persistence.cpp, we used std::time_t (representing the number of seconds since 1970) and std::tm (a struct containing separated year, month, day, hour, minute, second), along with functions like mktime and localtime_s/localtime_r. We implemented time storage, conversion, duration calculation (difftime), and formatted output. This is a foundational skill for operating system and logging system development.

Reference Material:https://en.cppreference.com/cpp/header/ctime

**Knowledge Point 10: Conditional Compilation (#ifdef _WIN32)**

How it is used in our code: 
In AdminMenu.cpp, we used #ifdef _WIN32 system("cls"); #else system("clear"); #endif. _WIN32 is a macro automatically defined by the compiler on the Windows platform. This preprocessor directive allows the same code to execute cls for clearing the screen when compiled on Windows, and clear when compiled on Linux/macOS, achieving cross-platform compatibility.

Reference Material: https://en.cppreference.com/cpp/preprocessor

**Knowledge Point 11: ANSI Escape Sequences (Terminal Color Control)**

How it is used in our code: 
In AdminMenu.cpp, we printed std::cout << "\033[1;31m[ ADMIN MODE ]\033[0m\n";. \033 is the ESC character. [1;31m tells the terminal to "use bold red font", and [0m means "reset all styles". This is a universal method to print colored text in a command-line terminal without introducing any graphics libraries.

Reference Material: https://en.wikipedia.org/wiki/ANSI_escape_code

**Knowledge Point 12: std::queue (Queue Container Adapter) and its core operations (push, front, pop, empty, size).**

How it is used in our code:
In ParkingLot.cpp, we used std::queue<std::unique_ptr<Vehicle>> to implement the waitingQueue_. This is a perfect real-world application of the First-In-First-Out (FIFO) principle.

When a vehicle arrives and the parking lot is full, we use the push() method to add the vehicle to the back of the queue.

When a parked vehicle leaves and frees up a space, our admitFromQueue() function accesses the vehicle that has been waiting the longest using front(), removes it from the queue using pop(), and assigns it the newly freed parking space.

Additionally, because std::queue does not support direct iteration, when we needed to generate a snapshot of the waiting queue for the admin menu display, we strategically moved elements out using front() and pop(), recorded their info, and then pushed them back in using push() to preserve the exact original order.

Reference Material: https://en.cppreference.com/cpp/container/queue, 
