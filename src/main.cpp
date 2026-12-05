#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include "PackageRegistry.h"
#include "DriverAssignmentManager.h"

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
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    std::cout << "Package Management System\n";
    int choice;
    while (readPositiveInt(
        "6. View assigned packages and delivery order\n"
        "5. Assign package to driver\n"
        "4. Add delivery driver\n"
        "3. Update package status\n"
        "2. View existing package\n"
        "1. Register package\n" 
        "0. Exit\nChoice: ", choice)) {
        if (choice > 6 || choice < 0) {
            std::cout << "Please select one of the values listed.\n";
            continue;
        }
        if (choice == 0) break;
        if (choice == 1) {
            std::string id, recipient, address, apartment, city, state, zip, facility, currentCity, currentState, currentZip;
            double length, width, height, weight;
            if (!readText("Tracking ID: ", id) ||
                !readText("Recipient: ", recipient) ||
                !readText("Destination Address:\nStreet address: ", address) ||
                !readText("Apartment (optional): ", apartment) ||
                !readText("City: ", city) ||
                !readText("State: ", state) ||
                !readText("ZIP code: ", zip) ||
                !readText("Intial Package Location:\nFacility: ", facility) ||
                !readText("City: ", currentCity) ||
                !readText("State: ", currentState) ||
                !readText("ZIP code: ", currentZip) ||
                !readPositiveDouble("Length (inches): ", length) ||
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
                std::cout << "Registered package: " << package.getPackageID()
                        << "\nStatus: " << package.getCurrentStatus().getStatusMessage()
                        << "\nTotal packages: " << registry.getPackages().size() << '\n';
            } else {
                std::cout << "Registration failed: " << error << '\n';
            }
        }
        if (choice == 2) {
            std::string id;
            readText("Tracking ID: ", id);
            int index = registry.getIndex(id);
            std::string message;
            if (index == -1) message = "Invalid Tracking ID or Package does not exist.";
            else message = registry.getPackages()[index].getPackageInfo();
            std::cout << message << std::endl;
        }

        if (choice == 3) {
            std::string id;
            std::string statusChoice;
            std::string newStatus;
            std::string errorMessage;

            if (!readText("Tracking ID: ", id)) break;

            // Find the package by its tracking ID.
            int index = registry.getIndex(id);

            if (index == -1) {
                std::cout << "Package not found.\n";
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
                        std::cout << "Delivery rescheduled successfully!\n";
                    }
                    else {
                        std::cout << "Rescheduling failed: "
                                << errorMessage << "\n";
                    }
                }
                else if (statusChoice == "2") {
                    if (manager.cancelDelivery(id, errorMessage)) {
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

            if (registry.updatePackageStatus(id, newStatus, errorMessage)) {
                std::cout << "Status updated successfully!\n"
                          << "Tracking ID: " << id << "\n"
                          << "Current Status: " << newStatus << "\n";
            }
            else {
                std::cout << "Status update failed: "
                          << errorMessage << "\n";
            }
        }

        if (choice == 4) {
            std::string driverID, city, state;
            int hour, minute;

            if (!readText("Driver ID: ", driverID) ||
                !readText("Delivery City: ", city) ||
                !readText("Delivery State: ", state) ||
                !readPositiveInt("Departure Hour (0-23): ", hour) ||
                !readPositiveInt("Departure Minute (0-59): ", minute)) break;

            Driver driver(driverID, city, state, hour, minute);

            if (manager.addDriver(driver)) { // addDriver uses driver.isValid() to check if the driver is valid and returns false if not
                std::cout << "Driver added successfully!\n";
            } else {
                std::cout << "Failed to add driver: Invalid driver information or Driver ID already exists.\n";
            }
        }

        if (choice == 5) {
            std::string packageID;
            std::string errorMessage;

            if (!readText("Enter Tracking ID: ", packageID)) break;

            if (manager.assignPackage(packageID, errorMessage)) {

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

        // Display a driver's assigned packages grouped by departure time and ordered by destination ZIP code.
        if (choice == 6) {
            std::string driverID;

            if (!readText("Driver ID: ", driverID)) break;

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

    }
    return 0;
}
