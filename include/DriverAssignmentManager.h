#ifndef DRIVER_ASSIGNMENT_MANAGER_H
#define DRIVER_ASSIGNMENT_MANAGER_H

#include <string>
#include <vector>
#include <chrono>
#include "Driver.h"
#include "PackageRegistry.h"

using std::string;
using std::vector;

// stores which driver was assigned to a specific package and when they will depart
struct DriverAssignment {
    string packageID;
    string driverID;
    std::chrono::system_clock::time_point departureTime;
};

class DriverAssignmentManager {
private:
    PackageRegistry& registry;
    vector<Driver> drivers;
    vector<DriverAssignment> assignments;

public:
    DriverAssignmentManager(PackageRegistry& registry);

    bool addDriver(const Driver& driver);
    bool restoreAssignment(const DriverAssignment& assignment);
    void clear();

    bool assignPackage(const string& packageID, string& errorMessage, std::chrono::system_clock::time_point now = std::chrono::system_clock::now());


    const vector<DriverAssignment>& getAssignments() const;
    const vector<Driver>& getDrivers() const; 

    // Finds the index of a driver with a matching id, returns -1 otherwise. 
    int getDriver(const string& driverID) const; 

    // Check whether a driver is registered.
    bool hasDriver(const string& driverID) const;

    // Return undelivered assigned packages in planned delivery order.
    vector<DriverAssignment> getAssignedPackages(
        const string& driverID
    ) const;

    // records a failed delivery for a package assigned to driver
    bool recordFailedDelivery(
        const string& packageID,
        const string& driverID,
        const string& failureReason,
        string& errorMessage,
        std::chrono::system_clock::time_point attemptTime = std::chrono::system_clock::now()
    );

    // Reschedules or cancels a failed delivery.
    bool reattemptDelivery(
        const string& packageID,
        string& errorMessage,
        std::chrono::system_clock::time_point now = std::chrono::system_clock::now()
    );

    bool cancelDelivery(
        const string& packageID,
        string& errorMessage
    );

};

#endif