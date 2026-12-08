
# CS410-Project4
Our CS410 Course Project


Project goal:
-

To develop a system that improves the organization and accessibility of package information from the initial intake through final delivery. The system should assist staff in managing packages and tracking their movement throughout the delivery process. This system should allow staff to register packages, manage deliveries, track and review a package's current and past delivery history. 


Stakeholders: 
-

- Customers (Person who sent the package)
- Delivery drivers
- Recipients (Person who receives the package)
- Customer Service
- Warehouse staff
- Dispatcher
- System Administrator 


Open questions:
-

1. Can customers use the system, and if so, what can they see?
2. What package information should each type of user be allowed to see?
3. What user roles should the system have, and what permissions should each role have?
4. What information should be required for each package when registering?
5. What information should be used to identify a package?
6. What information should be updated and stored in a package’s delivery history from intake to delivery?
7. How should users be able to search for packages?
8. How should packages enter the system? Are they registered at a company facility, received from external sellers such as Amazon, or submitted through another process?
9. Who should be notified when package information or status is updated?
10. How should packages be assigned to delivery drivers? Should assignments be automatic or manual, and should they be based on factors such as the package’s destination area?
11. What delivery statuses should the system support, and how can the status change?
12. Are there different delivery service levels, such as express and standard delivery?
13. How should the system handle failed delivery attempts, potentially many times?
14. How should the system handle delayed, lost, or refunded packages?
15. Which features should be prioritized for the first version of the system? Registration? Search? Or status updates?
16. What additional features should be considered after the core requirements are completed?


Assumptions and Design questions:
-

1. Is the delivery order entered manually or calculated automatically?
2. Which delivery statuses and transitions are allowed?
3. What date and time formats, time zone, and measurement units will the system use?
4. Should finished package deliveries forever stay in the system? Or is there a point where they should be deleted? 
5. Is the Package class doing too much? 
6. Is there too much coupling among any of the classes? 


Object Discovery Table (Current Build):
-


| Object | Data/Attributes | Behavior/Methods |
| ------ | --------------- | ---------------- |
| Location | address, apartment, city, state, zipCode | isValid(), getLocation(), getCity(), getState(), getZipCode() |
| Status | statusMessage, dateAndTime | readyToShip(), setTime(), getStatusMessage(), getDateAndTime() |
| Package | recipient, destination, packageID, dimensions, weight, requiresSignature, isFragile, initialLocation, locationHistory, statusHistory, intakeTime | isValid(), getPackageID(), getIntakeTime(), getDestination(), getPackageInfo(), getCurrentStatus(), updateStatus(), getStatusHistory(), getCurrentLocation(), getLocationHistory(), addLocation(), isDelivered() |
| PackageRegistry | packages | registerPackage(), isRegistered(), getPackages(), getIndex(), updatePackageStatus() |
| Driver | driverID, deliveryCity, deliveryState, departureHour, departureMinute | isValid(), getDriverID(), getDeliveryCity(), getDeliveryState(), getDepartureHour(), getDepartureMinute(), servesArea(), getNextDeparture() |
| DriverAssignment | packageID, driverID, departureTime | — |
| DriverAssignmentManager | registry, drivers, assignments | addDriver(), assignPackage(), getAssignments(), hasDriver(), getAssignedPackages() |
| Product | quantity | hasEnough() |


Object Discovery Table (Future):
-


| Object | Data/Attributes | Behavior/Methods |
| ------ | --------------- | ---------------- |
| Location | — | findDistance() |
| Package | deliveryAttempts | addDeliveryAttempt(), getDeliveryAttempts() |
| Driver | employeeName, truckID | findRoute() |
| DeliveryAttempt | attemptID, packageID, driverID, attemptTime, attemptDate, successful, failureReason | recordAttempt(), recordFailure(), isSuccessful() |


Class Diagrams:
-


| Location |
| -------- |
| - address : string <br>- apartment : string <br>- city : string <br>- state : string <br>- zipCode : string |
| + isValid() : bool <br>+ getLocation() : string <br>+ getCity() : string <br>+ getState() : string <br>+ getZipCode() : string |

| Status |
| ------ |
| - statusMessage : string <br>- dateAndTime : string |
| + readyToShip() : bool <br>+ setTime() : void <br>+ getStatusMessage() : string <br>+ getDateAndTime() : string |

| Package |
| ------- |
| - recipient : string <br>- destination : Location <br>- packageID : string <br>- dimensions : vector< double > <br>- weight : double <br>- requiresSignature : bool <br>- isFragile : bool <br>- initialLocation : Location <br>- locationHistory : vector< Location > <br>- statusHistory : vector< Status > <br>- intakeTime : chrono::system_clock::time_point |
| + isValid() : bool <br>+ getPackageID() : string <br>+ getIntakeTime() : chrono::system_clock::time_point <br>+ getDestination() : Location <br>+ getPackageInfo() : string <br>+ getCurrentStatus() : Status <br>+ updateStatus(newStatus : const Status&) : void <br>+ getStatusHistory() : vector< Status > <br>+ getCurrentLocation() : Location <br>+ getLocationHistory() : vector< Location > <br>+ addLocation(location : const Location&) : void <br>+ isDelivered() : bool |

| PackageRegistry |
| --------------- |
| - packages : vector< Package > |
| + registerPackage(package : const Package&, errorMessage : string&) : bool <br>+ isRegistered(packageID : const string&) : bool <br>+ getPackages() : const vector< Package >& <br>+ getIndex(packageID : string) : int <br>+ updatePackageStatus(packageID : const string&, newStatus : const string&, errorMessage : string&) : bool |

| Driver |
| ------ |
| - driverID : string <br>- deliveryCity : string <br>- deliveryState : string <br>- departureHour : int <br>- departureMinute : int |
| + isValid() : bool <br>+ getDriverID() : string <br>+ getDeliveryCity() : string <br>+ getDeliveryState() : string <br>+ getDepartureHour() : int <br>+ getDepartureMinute() : int <br>+ servesArea(destination : const Location&) : bool <br>+ getNextDeparture(earliestTime : chrono::system_clock::time_point) : chrono::system_clock::time_point |

| DriverAssignment (struct) |
| ------------------------- |
| + packageID : string <br>+ driverID : string <br>+ departureTime : chrono::system_clock::time_point |

| DriverAssignmentManager |
| ----------------------- |
| - registry : PackageRegistry& <br>- drivers : vector< Driver > <br>- assignments : vector< DriverAssignment > |
| + addDriver(driver : const Driver&) : bool <br>+ assignPackage(packageID : const string&, errorMessage : string&, now : chrono::system_clock::time_point) : bool <br>+ getAssignments() : const vector< DriverAssignment >& <br>+ hasDriver(driverID : const string&) : bool <br>+ getAssignedPackages(driverID : const string&) : vector< DriverAssignment > |

| Product |
| ------- |
| - quantity : int |
| + hasEnough(requested : int) : bool |

### Planned Class (Future)

| DeliveryAttempt |
| --------------- |
| - attemptID : int <br>- packageID : int <br>- driverID : int <br>- attemptTime : int <br>- attemptDate : vector< int > <br>- successful : bool <br>- failureReason : string |
| + recordAttempt(result : bool, time : int) : void <br>+ recordFailure(reason : string) : void <br>+ isSuccessful() : bool |


Design Decisions:
-

- **A Package has Locations.**
  - A Package contains its destination and location history. These values belong to the package and are modeled using composition.

- **A Package has Statuses.**
  - A Package owns its status history. Status updates are validated through `PackageRegistry::updatePackageStatus()` and recorded through `Package::updateStatus()`.

- **A Package has DeliveryAttempts (Future).**
  - A Package will own its delivery attempt records. `DeliveryAttempt` is a separate record rather than a subclass of `Status` because an attempt result and a delivery status represent different concepts.

- **A Driver has Packages.**
  - A Driver is associated with assigned packages. Driver does not own the packages, and removing a driver must not delete package records. Packages are stored in `PackageRegistry`, and their assignment records are managed by `DriverAssignmentManager` using package IDs, driver IDs, and scheduled departure times.

- **Packages are assigned automatically when requested.**
  - A package must have the `Ready to be Delivered` status before assignment. The system selects a driver based on the destination city, state, and earliest available departure time.
  - The earliest allowed departure time is determined by the later of the package's intake time and the current assignment time.
  - A package cannot be assigned more than once. After successful assignment, its status is updated to `Assigned`.

- **Delivery order is calculated automatically.**
  - Assigned packages are filtered by driver ID, excluding packages with the `Delivered` status.
  - Package ZIP codes are collected before sorting to avoid repeated registry lookups.
  - Packages are grouped by scheduled departure time and sorted by destination ZIP code in ascending order.
  - Packages with the same departure time and ZIP code retain their original assignment order through `std::stable_sort()`.
  - The original assignment records, package statuses, and status histories are not modified when viewing the delivery order.

- **Driver capacity and route optimization (Future).**
  - Currently, there is no limit on the number of packages assigned to a driver.
  - Package capacity limits, workload balancing, and distance-based route optimization may be considered in future versions.


Repository Structure:
-


| Directory / File | Description |
|---|---|
| `.github/workflows/` | GitHub Actions continuous integration workflow. |
| `data/` | Placeholder for project data. |
| `docs/Requirements/` | Project goal, stakeholders, and interview questions. |
| `include/` | C++ headers for the project classes and shared helpers. |
| `src/` | C++ implementations and the application entry point. |
| `tests/` | GoogleTest unit tests. |
| `CMakeLists.txt` | CMake configuration for building the application and tests. |
| `README.md` | Project overview, requirements context, and build/test instructions. |

```text
CS410-Project4/
├── .github/
│   └── workflows/
│       └── ci.yml
├── data/
│   └── .gitkeep
├── docs/
│   ├── .gitkeep
│   └── Requirements/
│       ├── interview-questions.md
│       ├── project_goal.md
│       └── stakeholders.md
├── include/
│   ├── Driver.h
│   ├── DriverAssignmentManager.h
│   ├── Location.h
│   ├── Package.h
│   ├── PackageRegistry.h
│   ├── Product.h
│   ├── Status.h
│   ├── isBlank.h
│   └── .gitkeep
├── src/
│   ├── Driver.cpp
│   ├── DriverAssignmentManager.cpp
│   ├── Location.cpp
│   ├── Package.cpp
│   ├── PackageRegistry.cpp
│   ├── Product.cpp
│   ├── Status.cpp
│   ├── main.cpp
│   └── .gitkeep
├── tests/
│   ├── test_delivery_order.cpp
│   ├── test_driver_assignment.cpp
│   ├── test_package_registration.cpp
│   ├── test_package_search.cpp
│   ├── test_package_status_history.cpp
│   ├── test_package_status_update.cpp
│   ├── test_product.cpp
│   └── .gitkeep
├── .gitignore
├── CMakeLists.txt
├── CONTRIBUTIONS.md
├── LICENSE
└── README.md
```

The `MyProject` executable is built in the `build/` directory, which is generated locally and is not tracked in the repository.


## Build and Test Instructions

### Prerequisites

- C++ compiler with C++17 support
- CMake 3.16 or later
- A compatible build tool (such as Ninja)
- SQLite 3 development library and headers

### Configure the Project

From the project root directory:

```bash
cmake -S . -B build
```

### Build the Project

```bash
cmake --build build
```

### Run the Application

After building, run the executable from the repository root:

**Linux/macOS:**
```bash
./build/MyProject
```

**Windows PowerShell (Ninja):**
```bash
.\build\MyProject.exe
```

The application creates `data/delivery.db` relative to the current working
directory, creating the `data/` directory if needed. It loads saved employees,
packages, histories, delivery attempts, and assignments at startup, then saves
the complete application state after each successful change. The database file
is local application data and is not tracked by Git.

### Run Automated Tests

**Run all tests:**
```bash
ctest --test-dir build --output-on-failure
```

**Run only the package search tests:**
```bash
ctest --test-dir build -R '^PackageSearchTest\.' --output-on-failure
```

**Run only the delivery order tests:**
```bash
ctest --test-dir build -R '^DeliveryOrderTest\.' --output-on-failure
```

The project uses GoogleTest for automated testing. These commands have been verified on Windows using CMake and the GNU C++ compiler.

The search tests cover invalid tracking IDs, empty IDs, optional apartment information, unavailable current locations, and package lookup among multiple registered packages.

The project also includes tests for package registration, status updates, status history, driver assignment, and delivery order.

The delivery order tests cover driver validation, empty assignments, driver-specific package lists, ZIP code sorting, stable ordering for packages with the same ZIP code, departure scheduling, delivered package exclusion, and status history preservation.

The program's interactive menu can also be tested manually using the steps in the Using the Application section.


## Using the Application

If there is no preexisting admin data found on the device, the program opens with this menu. 

```
No preexisting data found.
To get started, create your system admim ID. 
ID: 
```

Enter a nonempty string that will represent the ID of a new system administrator and then type enter. You will then be presented the main menu. 

If there is preexisting admin data found on the device, the program opens with this menu. 

```
Type your id to login. Type nothing to exit the program.
ID: 
```
Enter a nonempty string of an existing employee ID and then type enter. If the ID exists you will be logged in as that employee. If it does not exist then you will be asked to type an existing ID. If an empty string is entered, the program closes. 

After logging in or registering the first system administrator, the program opens the main menu. 

```text
Package Management System
8. Change administrative permissions
7. Add employee
6. Lookup employee
5. Register package
4. Assign package to driver
3. View assigned packages and delivery order
2. Update package status
1. View existing package
0. Exit
```

This menu differs depending on your permissions. If you are logged in as a system administrator you have access to every option. As a administrator you have access up to option 6 and as a delivery driver you have access up to option 3. 

To use the main menu, enter a menu number and press Enter. After each successful operation, the menu appears again. The system starts empty and keeps packages, drivers, and assignment records in memory for the current session. Choose `0` to exit.

### Look Up a Package by Tracking ID

Choose `1` and enter the tracking ID used during registration. The lookup is case-sensitive. A match displays the package information, including the recipient, destination, tracking ID, dimensions, weight, signature and fragile flags, current location, and status information. Packages registered through this menu default both flags to `No`. If you search while logged in as a delivery driver, you can only see packages that are assigned to you. 

As a system administrator or administrator, if there is no match in the current session, the program displays `Invalid Tracking ID or Package does not exist.` As a delivery driver if there is no match in the current session, the program displays `Invalid tracking ID, Package does not exist, or you do not have permission to view this Package.`

### Update Package Status

Choose `2` and enter the tracking ID of a registered package. As a delivery driver, you can only update packages assigned to you. 

The system displays the current status and the available status options:

```text
1. Ready to be Delivered
2. Out for Delivery
3. Delivered
4. Delivery Failed
```

Select a new status. The system records the updated status and its timestamp in the package's status history.

The `Assigned` status is added automatically when a package is successfully assigned to a driver through option `4`.

As a system administrator or administrator, if the package does not exist, the program displays `Package not found.` As a delivery driver, if the package does not exist or you do not have permission to see it, the program displays `Invalid tracking ID, Package does not exist, or you do not have permission to view this Package.` If an invalid status option is selected, the program displays `Invalid status selection.`

### View Assigned Packages and Delivery Order

Choose `3` and enter a registered driver ID. If you are logged in a delivery driver, your driver ID is automatically used. 

Packages with the `Delivered` status are excluded from the delivery order. Only remaining deliveries are displayed.

The system displays the following information:

- Driver ID
- Total number of remaining assigned packages
- Scheduled departure dates and times
- Planned delivery order
- Tracking ID and destination address of each package

Packages are grouped by scheduled departure time and sorted by destination ZIP code in ascending order. Packages with the same departure time and ZIP code retain their original assignment order.

Delivery numbering starts at 1 for each departure schedule.

Example:

```text
Driver ID: D001
Total assigned packages: 4

Scheduled Departure: Sun Nov 29 23:59:00 2026
1. PKG003
   Destination: 300 Adams St Boston, MA 02118
2. PKG002
   Destination: 200 Park St Boston, MA 02125
3. PKG004
   Destination: 400 School St Boston, MA 02125
4. PKG001
   Destination: 100 Main St Boston, MA 02127
```

If no packages are assigned to the driver, the program displays:

```text
No packages assigned to this driver.
```

If the driver ID does not exist, the program displays:

```text
Driver not found.
```

The planned delivery order is based on ZIP code sorting rather than actual driving distance or route optimization. Viewing assigned packages does not modify the original assignment records.

### Assign a Package to a Driver

Choose `4` and enter the tracking ID of a registered package.

The package must have the `Ready to be Delivered` status and must not already be assigned to a driver.

The system automatically selects a driver who serves the package's destination city and state and has the earliest available departure time based on the current assignment time and the package's intake time.

Successful assignment displays the tracking ID, assigned driver ID, and scheduled departure time. The package status is updated to `Assigned`.

If no registered driver serves the destination area, the assignment fails and an error message is displayed.

### Register a Package

Choose `5` and enter each value on its own line.

1. Enter a unique tracking ID and the recipient's name.
2. Enter the destination street address, apartment, city, state, and ZIP code. Press Enter at the apartment prompt to leave it blank. The ZIP code is read as text, so a leading zero is preserved.
3. Enter the initial package location, including the facility name, city, state, and ZIP code.
4. Enter the length, width, and height in inches, then the weight in pounds. Each measurement must be a positive, finite number. The program repeats the measurement prompt if the input is invalid.

Successful registration prints the tracking ID, the initial status (`Registered`), and the total number of packages in the session. A duplicate ID or missing required text causes registration to fail and returns you to the menu.

### Lookup an employee

Choose `6` and enter the ID of any employee. The lookup is case-sensitive. A match with any type of employee display their ID and their role in the company. A match with a delivery driver will also display their delivery city, state, and the time they departure. 

If there is no match in the current session, the program displays `No employee found with matching ID.`

### Add an Employee

Choose `7` and you are presented with the following question. 

```
What type of employee would like to add?
2. Delivery Driver
1. Administrator
0. System Administrator
Choice:
```

Selecting `0` will ask you to enter a unique admin ID to create a new system administrator. 
Selecting `1` will ask you to enter a unique admin ID to create a new administrator. 
Selecting `2` will ask you for the following information to create a new delivery driver:
1. Enter a unique driver ID.
2. Enter the delivery city.
3. Enter the delivery state.
4. Enter the departure hour (0–23).
5. Enter the departure minute (0–59).

Successful administrator or system administrator registration displays `Admin successfully registered.`
Successful delivery driver registration displays `Driver added successfully!`

Duplicate IDs from any employee and invalid employee information are rejected.

### Change an Employee's Administrative Permissions

Choose `8` and enter the ID of an administrative employee. The lookup is case-sensitive. A match with an administrative employee will change their administrative positions to be the opposite of their current role. Therefore, if the searched employee is a system administrator they will be turned into an administrator and vice versa. 

Successful change in permissions displays `Employee role successfully modified. This employee is now a system administrator.` or `Employee role successfully modified. This employee is now an administrator.` depending on the new role of the employee. 

If there is no match in the current session, the program displays `Admin could not be found.`

You cannot change your own permissions. 
