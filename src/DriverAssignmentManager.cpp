#include "DriverAssignmentManager.h"
#include <stdexcept>
#include <algorithm>


using std::string;
using std::vector;

DriverAssignmentManager::DriverAssignmentManager(
    PackageRegistry& registry
) : registry(registry) {
}

// adds a driver to the list of available drivers
bool DriverAssignmentManager::addDriver(const Driver& driver) {
    if (!driver.isValid()) {
        return false;
    }
    
    // prevent duplicate driver IDs
    for (const Driver& existingDriver : drivers) {
        if (existingDriver.getDriverID() == driver.getDriverID()) {
            return false;
        }
    }

    drivers.push_back(driver);
    return true;
}

bool DriverAssignmentManager::restoreAssignment(
    const DriverAssignment& assignment
) {
    if (registry.getIndex(assignment.packageID) == -1 ||
        !hasDriver(assignment.driverID)) {
        return false;
    }

    for (const DriverAssignment& existing : assignments) {
        if (existing.packageID == assignment.packageID) {
            return false;
        }
    }

    assignments.push_back(assignment);
    return true;
}

void DriverAssignmentManager::clear() {
    drivers.clear();
    assignments.clear();
}
// attempts to assign a registered package to a driver. 
// will return true if success, or false with an error message
bool DriverAssignmentManager::assignPackage(
    const string& packageID,
    string& errorMessage,
    std::chrono::system_clock::time_point now
) {
    // find the package in the registry using its trackingID
    int index = registry.getIndex(packageID);

    // returns -1 if package doesnt exist
    if (index == -1) {
        errorMessage = "package not found.";
        return false;
    }

    const Package& package = registry.getPackages()[index];



    // checks whether this package was already assigned to a driver
    // prevents assigning the same package twice
    for (const DriverAssignment& assignment : assignments) {
        if (assignment.packageID == packageID) {
            errorMessage = "package already assigned.";
            return false;
        }
    }

    // only packages marked "Ready to be Delivered" can be assigned
    if (package.getCurrentStatus().getStatusMessage() != "Ready to be Delivered") {
        errorMessage = "package is not ready to be delivered.";
        return false;
    }
    
    // earliest date/time a driver is allowed to leave with the package is the current time (since we can't assign a driver to a departure in the past)
    auto earliestTime = now;

    // if the package's intake time is later than the current time,
    // then the earliest time a driver can leave with the package is the package's intake time
    // makes sure the driver doesnt leave before the package arrives
    if (package.getIntakeTime() > earliestTime) {
        earliestTime = package.getIntakeTime();
    }

    // keep track of the best driver
    const Driver* bestDriver = nullptr;

    // departure time of the best driver
    std::chrono::system_clock::time_point bestDeparture;

    // goes through every available driver and finds the best match
    for (const Driver& driver : drivers) {
        if (!driver.servesArea(package.getDestination())) {
            continue;
        }

        // find driver's next depature after our earliest allowed time
        std::chrono::system_clock::time_point departure;

        try {
            departure = driver.getNextDeparture(earliestTime);
        } catch (const std::runtime_error& error) {
            errorMessage = error.what();
            return false;
        }

        // select this driver if no driver assigned yet, OR this driver departs earlier than our current best driver
        if (bestDriver == nullptr || departure < bestDeparture) {
            bestDriver = &driver;
            bestDeparture = departure;
        }
    }

    // if no driver serves the delivery area, we couldn't assign a driver to this package
    if (bestDriver == nullptr) {
        errorMessage = "no driver serves this delivery area.";
        return false;
    }

    if (!registry.updatePackageStatus(packageID, "Assigned", errorMessage)) {
        return false;
    }

    // Save the selected driver and departure time
    assignments.push_back({
        packageID,
        bestDriver->getDriverID(),
        bestDeparture
    });

    errorMessage.clear();
    return true;
}

const vector<DriverAssignment>& DriverAssignmentManager::getAssignments() const {
    return assignments;
}

const vector<Driver>& DriverAssignmentManager::getDrivers() const {
    return drivers;
}

// Returns the id of an existing driver. Returns -1 if not found. 
int DriverAssignmentManager::getDriver(const string& driverID) const {
    for (int i = 0; i < drivers.size(); i++) {
        if (drivers[i].getDriverID().compare(driverID) == 0) return i;
    }
    return -1;
}

// Checks whether a driver with the given ID is registered.
bool DriverAssignmentManager::hasDriver(
    const string& driverID
) const {
    for (const Driver& driver : drivers) {
        if (driver.getDriverID() == driverID) {
            return true;
        }
    }

    return false;
}


// Returns undelivered assigned packages sorted by departure time
// and destination ZIP code, preserving the assignment order for ties.
vector<DriverAssignment> DriverAssignmentManager::getAssignedPackages(
    const string& driverID
) const {
    struct DeliveryEntry {
        DriverAssignment assignment;
        string zipCode;
    };

    vector<DeliveryEntry> deliveryEntries;

    // Collect undelivered packages and their ZIP codes before sorting.
    for (const DriverAssignment& assignment : assignments) {
        if (assignment.driverID != driverID) {
            continue;
        }

        int index = registry.getIndex(assignment.packageID);

        if (index == -1) {
            continue;
        }

        const Package& package = registry.getPackages()[index];

        string status = package.getCurrentStatus().getStatusMessage();

        if (package.isDelivered() ||
            status == "Delivery Failed" ||
            status == "Cancelled") {
            continue;
        }

        deliveryEntries.push_back({
            assignment,
            package.getDestination().getZipCode()
        });
    }

    // Sort by departure time, then by destination ZIP code.
    std::stable_sort(
        deliveryEntries.begin(),
        deliveryEntries.end(),
        [](const DeliveryEntry& a, const DeliveryEntry& b) {
            if (a.assignment.departureTime != b.assignment.departureTime) {
                return a.assignment.departureTime < b.assignment.departureTime;
            }

            return a.zipCode < b.zipCode;
        }
    );

    vector<DriverAssignment> assignedPackages;

    for (const DeliveryEntry& entry : deliveryEntries) {
        assignedPackages.push_back(entry.assignment);
    }

    return assignedPackages;
}


// verify driver is assigned to package, then record failed delivery attempt in package's history
bool DriverAssignmentManager::recordFailedDelivery(
    const string& packageID,
    const string& driverID,
    const string& failureReason,
    string& errorMessage,
    std::chrono::system_clock::time_point attemptTime
) {
    if (registry.getIndex(packageID) == -1) {
        errorMessage = "package not found.";
        return false;
    }

    // verify that the package is assigned to that specific driver.
    for (const DriverAssignment& assignment : assignments) {
        if (assignment.packageID == packageID) {
            if (assignment.driverID != driverID) {
                errorMessage = "package is not assigned to this driver.";
                return false;
            }

            return registry.recordFailedDelivery(
                packageID,
                driverID,
                failureReason,
                errorMessage,
                attemptTime
            );
        }
    }

    errorMessage = "package has not been assigned.";
    return false;
}


// Reschedules a failed delivery with best available driver and earliest departure time after the last failed attempt.
bool DriverAssignmentManager::reattemptDelivery(
    const string& packageID,
    string& errorMessage,
    std::chrono::system_clock::time_point now
) {
    int index = registry.getIndex(packageID);

    if (index == -1) {
        errorMessage = "package not found.";
        return false;
    }

    const Package& package = registry.getPackages()[index];

    for (DriverAssignment& assignment : assignments) {
        if (assignment.packageID != packageID) {
            continue;
        }

        // ensure the new departure is after the most recent failed attempt
        auto earliestTime = now;
        const auto& attempts = package.getDeliveryAttempts();
        
        if (!attempts.empty() && earliestTime <= attempts.back().getAttemptTime()) {
            earliestTime = attempts.back().getAttemptTime() + std::chrono::seconds(1);
        }

        const Driver* bestDriver = nullptr;
        std::chrono::system_clock::time_point bestDeparture;


        for (const Driver& driver : drivers) {
            if (!driver.servesArea(package.getDestination())) {
                continue;
            }

            auto driverEarliestTime = earliestTime;

            // prevent reassigning the package to same delivery trip
            if (driver.getDriverID() == assignment.driverID &&
                driverEarliestTime <= assignment.departureTime) {
                driverEarliestTime = assignment.departureTime + std::chrono::seconds(1);
            }

            std::chrono::system_clock::time_point departure;

            try {
                departure = driver.getNextDeparture(driverEarliestTime);
            } catch (const std::runtime_error& error) {
                errorMessage = error.what();
                return false;
            }

            if (bestDriver == nullptr || departure < bestDeparture) {
                bestDriver = &driver;
                bestDeparture = departure;
            }
        }

        if (bestDriver == nullptr) {
            errorMessage = "no driver serves this delivery area.";
            return false;
        }

        // update package status and existing driver assignment
        if (!registry.resolveFailedDelivery(packageID, "Assigned", errorMessage)) {
            return false;
        }

        assignment.driverID = bestDriver->getDriverID();
        assignment.departureTime = bestDeparture;

        errorMessage.clear();
        return true;
    }

    errorMessage = "package has not been assigned.";
    return false;
}

// Cancels a failed delivery
bool DriverAssignmentManager::cancelDelivery(
    const string& packageID,
    string& errorMessage
) {
    return registry.resolveFailedDelivery(
        packageID, "Cancelled", errorMessage
    );
}