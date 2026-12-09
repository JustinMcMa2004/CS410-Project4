#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include "PackageRegistry.h"
#include "DriverAssignmentManager.h"
#include "AdminRegistry.h"
#include "DatabaseManager.h"

#include <ctime>


namespace {
// Read and trim user input.
bool readText(const std::string& prompt, std::string& value) {
    std::cout << prompt;
    if (!std::getline(std::cin, value)) return false;
    const auto first = value.find_first_not_of(" \t\r\n");
    value = first == std::string::npos ? "" :
        value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
    return true;
}

// Keep prompting until the user enters a valid positive double.
bool readPositiveDouble(const std::string& prompt, double& value) {
    std::string line;
    while (readText(prompt, line)) {
        std::istringstream input(line);
        char extra;
        if ((input >> value) && !(input >> extra) &&
            std::isfinite(value) && value > 0) return true;
        std::cout << "Enter a positive, finite number.\n";
    }
    return false;
}

// Keep prompting until the user enters a valid positive int.
bool readPositiveInt(const std::string& prompt, int& value) {
    std::string line;
    while (readText(prompt, line)) {
        std::istringstream input(line);
        char extra;
        if ((input >> value) && !(input >> extra) &&
            std::isfinite(value) && value >= 0) return true;
        std::cout << "Enter a nonnegative, finite number.\n";
    }
    return false;
}

}
int main() {
    DatabaseManager databaseManager;
    std::string databaseError;
    if (!databaseManager.initialize(databaseError)) {
        std::cerr << "Database initialization failed: "
                  << databaseError << '\n';
        return 1;
    }

    PackageRegistry registry;
    DriverAssignmentManager manager(registry);
    AdminRegistry adminRegistry;
    if (!databaseManager.loadAll(registry, manager, adminRegistry, databaseError)) {
        std::cerr << "Could not load saved data: " << databaseError << '\n';
        return 1;
    }

    const auto persistChanges = [&]() {
        if (!databaseManager.saveAll(
                registry, manager, adminRegistry, databaseError
            )) {
            std::cerr << "Could not save data: " << databaseError << '\n';
            return false;
        }
        return true;
    };

    std::string userID;
    int maxPermissions;
    // std::string test;
    // adminRegistry.registerAdmin(Admin("AS0001", true), test); // Used to test the else statment. maxPermissions = 8.
    // adminRegistry.registerAdmin(Admin("AS0002", false), test); // Used to test the else statement. maxPermissions = 6.
    // manager.addDriver(Driver("D00001", "Boston", "MA", 8, 0)); // Used to test the else statement. maxPermissions = 3.
    if (adminRegistry.getAdmins().size() == 0) {
        std::string errorMessage;
        std::cout << "No preexisting data found." << std::endl;
        std::cout << "To get started, create your system admim ID. " << std::endl;
        while (adminRegistry.getAdmins().size() == 0) {
            if (!readText("ID: ", userID)) return 0;
            if (manager.hasDriver(userID)) {
                std::cout << "An employee with a matching ID already exists."
                          << std::endl;
                continue;
            }
            const bool registered =
                adminRegistry.registerAdmin(Admin(userID, true), errorMessage);
            std::cout << errorMessage << std::endl;
            if (registered && !persistChanges()) return 1;
        }
        maxPermissions = 8;
    }
    else {
        int index = -1;
        std::cout << "Type your id to login. Type nothing to exit the program." << std::endl;
        while (index == -1) {
            if (!readText("ID: ", userID)) return 0;
            if (userID == "") return 0;
            index = adminRegistry.getAdmin(userID);
            if (index != -1) {
                if (adminRegistry.getAdmins()[index].getIsSystemAdmin()) maxPermissions = 8;
                else maxPermissions = 6;
                break;
            }
            index = manager.getDriver(userID);
            if (index != -1) {
                maxPermissions = 3;
                break;
            }
            std::cout << "Employee with ID does not exist." << std::endl;
        }
    }

    std::string message;
    if (maxPermissions >= 8) {
        message += "8. Change administrative permissions\n"; 
        message += "7. Add employee\n";
    }
    if (maxPermissions >= 6) {
        message += "6. Lookup employee\n"; 
        message += "5. Register package\n";
        message += "4. Assign package to driver\n";
    }
    message += "3. View assigned packages and delivery order\n"; 
    message += "2. Update package status\n";
    message += "1. View existing package\n";
    message += "0. Exit\nChoice: ";
    std::cout << "Package Management System\n";
    int choice;
    while (readPositiveInt(message, choice)) {
        // Reload so this action starts from the latest saved data.
        registry = PackageRegistry();
        manager.clear();
        adminRegistry = AdminRegistry();
        if (!databaseManager.loadAll(registry, manager, adminRegistry, databaseError)) {
            std::cerr << "Could not load saved data: " << databaseError << '\n';
            return 1;
        }

        if (choice > maxPermissions || choice < 0) {
            std::cout << "Please select one of the values listed.\n";
            continue;
        }
        if (choice == 0) break;
        if (choice == 1) {
            std::string id;
            readText("Tracking ID: ", id);
            if (maxPermissions >= 6) {
                int index = registry.getIndex(id);
                std::string message;
                if (index == -1) message = "Invalid Tracking ID or Package does not exist.";
                else message = registry.getPackages()[index].getPackageInfo();
                std::cout << message << std::endl;
            }
            else {
                vector<DriverAssignment> viewableAssignments = manager.getAssignedPackages(userID); 
                std::string message = "Invalid tracking ID, Package does not exist, or you do not have permission to view this Package.";
                int index = -1;
                for (DriverAssignment assignment : viewableAssignments) {
                    if (assignment.packageID == id) {
                        index = registry.getIndex(id);
                        if (index == -1) continue; 
                        else message = registry.getPackages()[index].getPackageInfo();
                        break;
                    } 
                }
                std::cout << message << std::endl;
            }
        }

        if (choice == 2) {
            std::string id;
            std::string statusChoice;
            std::string newStatus;
            std::string errorMessage;

            if (!readText("Tracking ID: ", id)) break;

            // Find the package by its tracking ID.
            int index = -1;
            if (maxPermissions >= 6) index = registry.getIndex(id);
            else {
                vector<DriverAssignment> viewableAssignments = manager.getAssignedPackages(userID); 
                for (DriverAssignment assignment : viewableAssignments) {
                    if (assignment.packageID == id) {
                        index = registry.getIndex(id);
                        std::string message;
                        if (index == -1) message = "Invalid Tracking ID or Package does not exist.";
                        else message = registry.getPackages()[index].getPackageInfo();
                        std::cout << message << std::endl;
                        break;
                    }
                }
            }

            if (index == -1) {
                std::cout << "Package not found or you do not have permission to view this Package.\n";
                continue;
            }

            // Show the current status before updating it.
            std::string currentStatus =
                registry.getPackages()[index].getCurrentStatus().getStatusMessage();

            std::cout << "Current Status: " << currentStatus << "\n\n";

            // new options for packages with a failed delivery
            if (currentStatus == "Delivery Failed") {
                std::cout << "1. Reattempt Delivery\n"
                        << "2. Cancel Delivery\n"
                        << "0. Return to Main Menu\n";

                if (!readText("Choice: ", statusChoice)) break;

                if (statusChoice == "1") {
                    if (manager.reattemptDelivery(id, errorMessage)) {
                        if (!persistChanges()) return 1;
                        std::cout << "Delivery rescheduled successfully!\n";
                    }
                    else {
                        std::cout << "Rescheduling failed: "
                                << errorMessage << "\n";
                    }
                }
                else if (statusChoice == "2") {
                    if (manager.cancelDelivery(id, errorMessage)) {
                        if (!persistChanges()) return 1;
                        std::cout << "Delivery cancelled successfully!\n";
                    }
                    else {
                        std::cout << "Cancellation failed: "
                                << errorMessage << "\n";
                    }
                }
                else if (statusChoice != "0") {
                    std::cout << "Invalid selection.\n";
                }

                continue;
            }

            // Cancelled packages cannot receive further status updates.
            if (currentStatus == "Cancelled") {
                std::cout << "This delivery has been cancelled.\n";
                continue;
            }


            std::cout << "Select new status:\n"
                      << "1. Ready to be Delivered\n"
                      << "2. Out for Delivery\n"
                      << "3. Delivered\n"
                      << "4. Delivery Failed\n";
            if (!readText("Choice: ", statusChoice)) break;

            if (statusChoice == "1") {
                newStatus = "Ready to be Delivered";
            }
            else if (statusChoice == "2") {
                newStatus = "Out for Delivery";
            }
            else if (statusChoice == "3") {
                newStatus = "Delivered";
            }
            else if (statusChoice == "4") {
                std::string driverID, failureReason;

                if (!readText("Driver ID: ", driverID) ||
                    !readText("Failure Reason: ", failureReason)) {
                    break;
                }

                if (manager.recordFailedDelivery(
                    id, driverID, failureReason, errorMessage
                )) {
                    if (!persistChanges()) return 1;
                    std::cout << "Failed delivery recorded successfully!\n";
                }
                else {
                    std::cout << "Failed to record delivery attempt: "
                            << errorMessage << "\n";
                }

                continue;
            }
            else {
                std::cout << "Invalid status selection.\n";
                continue;
            }

            const Package& package = registry.getPackages()[index];
            Location locationToRecord = package.getCurrentLocation();
            if (newStatus == "Delivered") {
                locationToRecord = package.getDestination();
            } else {
                std::string locationChoice;
                if (!readText(
                        "1. New location\n"
                        "2. Same location\nChoice: ",
                        locationChoice
                    )) {
                    break;
                }

                if (locationChoice == "1") {
                    std::string address, apartment, city, state, zipCode;
                    if (!readText("Street address: ", address) ||
                        !readText("Apartment (optional): ", apartment) ||
                        !readText("City: ", city) ||
                        !readText("State: ", state) ||
                        !readText("ZIP code: ", zipCode)) {
                        break;
                    }

                    locationToRecord = Location(
                        address, apartment, city, state, zipCode
                    );
                    if (!locationToRecord.isValid()) {
                        std::cout << "Location must include an address, city, "
                                     "state, and ZIP code.\n";
                        continue;
                    }
                } else if (locationChoice != "2") {
                    std::cout << "Invalid location selection.\n";
                    continue;
                }
            }

            if (registry.updatePackageStatus(id, newStatus, errorMessage)) {
                if (!persistChanges()) return 1;
                if (!databaseManager.appendLocation(
                        id, locationToRecord, databaseError
                    )) {
                    std::cerr << "Status was updated, but could not save "
                                 "location history: "
                              << databaseError << '\n';
                    return 1;
                }
                std::cout << "Status updated successfully!\n"
                          << "Tracking ID: " << id << "\n"
                          << "Current Status: " << newStatus << "\n";
            }
            else {
                std::cout << "Status update failed: "
                          << errorMessage << "\n";
            }
        }
        // Display a driver's assigned packages grouped by departure time and ordered by destination ZIP code.
        if (choice == 3) {
            std::string driverID;

            if (maxPermissions == 3) driverID = userID;
            else if (!readText("Driver ID: ", driverID)) break;

            if (!manager.hasDriver(driverID)) {
                std::cout << "Driver not found.\n";
                continue;
            }

            const auto assignedPackages =
                manager.getAssignedPackages(driverID);

            if (assignedPackages.empty()) {
                std::cout << "No pending deliveries for this driver.\n";
                continue;
            }

            std::cout << "\nDriver ID: " << driverID << "\n"
                      << "Total assigned packages: "
                      << assignedPackages.size() << "\n";

            std::chrono::system_clock::time_point currentDeparture;
            int deliveryOrder = 0;

            for (const DriverAssignment& assignment : assignedPackages) {
                if (deliveryOrder == 0 ||
                    assignment.departureTime != currentDeparture) {

                    currentDeparture = assignment.departureTime;
                    deliveryOrder = 0;

                    std::time_t departure =
                        std::chrono::system_clock::to_time_t(currentDeparture);

                    std::cout << "\nScheduled Departure: "
                              << std::ctime(&departure);
                }

                int index = registry.getIndex(assignment.packageID);

                if (index == -1) continue;

                const Package& package = registry.getPackages()[index];

                std::cout << ++deliveryOrder << ". "
                          << assignment.packageID << "\n"
                          << "   Destination: "
                          << package.getDestination().getLocation() << "\n";
            }

            std::cout << "\n";
        }
        if (choice == 4) {
            std::string packageID;
            std::string errorMessage;

            if (!readText("Enter Tracking ID: ", packageID)) break;

            if (manager.assignPackage(packageID, errorMessage)) {
                if (!persistChanges()) return 1;

                const DriverAssignment& assignment = manager.getAssignments().back();

                std::time_t departure = std::chrono::system_clock::to_time_t(
                    assignment.departureTime
                );

                std::cout << "Package assigned successfully!\n";
                std::cout << "Tracking ID: " << assignment.packageID << "\n";
                std::cout << "Assigned Driver: " << assignment.driverID << "\n";
                std::cout << "Scheduled Departure: " << std::ctime(&departure);
            }
            else {
                std::cout << "Assignment failed: " << errorMessage << "\n";

            }
        }
        if (choice == 5) {
            std::string id, recipient, address, apartment, city, state, zip, facility, currentCity, currentState, currentZip;
            double length, width, height, weight;
            if (!readText("Tracking ID: ", id) ||
                !readText("Recipient: ", recipient) ||
                !readText("\n====== Destination Address ======\n\nStreet address: ", address) ||
                !readText("Apartment (optional): ", apartment) ||
                !readText("City: ", city) ||
                !readText("State: ", state) ||
                !readText("ZIP code: ", zip) ||
                !readText("\n====== Initial Package Location ======\n\nFacility: ", facility) ||
                !readText("City: ", currentCity) ||
                !readText("State: ", currentState) ||
                !readText("ZIP code: ", currentZip) ||
                !readPositiveDouble("\n====== Dimensions ======\n\nLength (inches): ", length) ||
                !readPositiveDouble("Width (inches): ", width) ||
                !readPositiveDouble("Height (inches): ", height) ||
                !readPositiveDouble("Weight (pounds): ", weight)) break;
            // Create a package using the provided information.
            Location destination(address, apartment, city, state, zip);
            Location initialLocation(facility, "", currentCity, currentState, currentZip);
            Package package(recipient, destination, id, {length, width, height}, weight, initialLocation);
            
            std::string error;
            
            // Register the package and display the result.
            if (registry.registerPackage(package, error)) {
                if (!persistChanges()) return 1;
                std::cout << "Registered package: " << package.getPackageID()
                        << "\nStatus: " << package.getCurrentStatus().getStatusMessage()
                        << "\nTotal packages: " << registry.getPackages().size() << '\n';
            } else {
                std::cout << "Registration failed: " << error << '\n';
            }
        }
        if (choice == 6) {
            std::string id;
            readText("Employee ID: ", id);
            int index = adminRegistry.getAdmin(id);
            if (index != -1) {
                std::cout << adminRegistry.getAdmins()[index].getInformation() << std::endl;
                continue;
            }
            index = manager.getDriver(id);
            if (index != -1) {
                std::cout << manager.getDrivers()[index].getInformation() << std::endl;
                continue;
            }
            std::cout << "No employee found with matching ID." << std::endl;
        }
        if (choice == 7) {
            int employeeType;
            std::cout << "What type of employee would like to add?" << std::endl;
            if (!readPositiveInt(
                "2. Delivery Driver\n"
                "1. Administrator\n"
                "0. System Administrator\nChoice: ", 
                employeeType)) {break;}
            if (employeeType > 2 || employeeType < 0) {
                std::cout << "Please select one of the values listed." << std::endl;
                continue;
            }
            if (employeeType == 2) {
                std::string driverID, city, state;
                int hour, minute;

                if (!readText("Driver ID: ", driverID) ||
                    !readText("Delivery City: ", city) ||
                    !readText("Delivery State: ", state) ||
                    !readPositiveInt("Departure Hour (0-23): ", hour) ||
                    !readPositiveInt("Departure Minute (0-59): ", minute)) break;

                    if (adminRegistry.getAdmin(driverID) != -1) {
                        std::cout << "An employee with this ID already exists." << std::endl;
                        continue;
                    }
                Driver driver(driverID, city, state, hour, minute);

                if (manager.addDriver(driver)) { // addDriver uses driver.isValid() to check if the driver is valid and returns false if not
                    if (!persistChanges()) return 1;
                    std::cout << "Driver added successfully!\n";
                } else {
                    std::cout << "Failed to add driver: Invalid driver information or Driver ID already exists.\n";
                }
            }
            if (employeeType == 1) {
                std::string adminID, errorMessage;
                if (!readText("Admin ID: ", adminID)) break;
                if (manager.getDriver(adminID) != -1) {
                    std::cout << "An employee with this ID already exists." << std::endl;
                    continue;
                }
                const bool registered =
                    adminRegistry.registerAdmin(Admin(adminID, false), errorMessage);
                std::cout << errorMessage << std::endl;
                if (registered && !persistChanges()) return 1;
            }
            if (employeeType == 0) {
                std::string adminID, errorMessage;
                if (!readText("Admin ID: ", adminID)) break;
                if (manager.getDriver(adminID) != -1) {
                    std::cout << "An employee with this ID already exists." << std::endl;
                    continue;
                }
                const bool registered =
                    adminRegistry.registerAdmin(Admin(adminID, true), errorMessage);
                std::cout << errorMessage << std::endl;
                if (registered && !persistChanges()) return 1;
            }
        }
        if (choice == 8) {
            std::string id;
            std::string errorMessage;
            readText("Employee ID: ", id);
            if (id.compare(userID) == 0) {
                std::cout << "You cannot change your own permissions." << std::endl;
                continue;
            }
            const bool changed = adminRegistry.changeAdminRoles(id, errorMessage);
            std::cout << errorMessage << std::endl;
            if (changed && !persistChanges()) return 1;
        }
    }
    return 0;
}
