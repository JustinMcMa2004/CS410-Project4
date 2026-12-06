#include "PackageRegistry.h"
#include "isBlank.h"
#include <ctime>

using std::string;
using std::vector;

// Check whether a delivery status is valid.
static bool isValidDeliveryStatus(const string& status) {
    return status == "Ready to be Delivered" ||
            status == "Assigned" ||
           status == "Out for Delivery" ||
           status == "Delivered";
    }

// check whether a package with this tracking ID already exists
bool PackageRegistry::isRegistered(const string& packageID) const {
    for (const Package& package : packages) {
        if (package.getPackageID() == packageID) {
            return true;
        }
    }

    return false;
}

// register package only if its info is valid and ID is unique
bool PackageRegistry::registerPackage(
    const Package& package,
    string& errorMessage
) {
    // reject packages with missing or invalid info
    if (!package.isValid()) {
        errorMessage = "package could not be registered, missing information.";
        return false;
    }

    // reject duplicate tracking IDs (already registered ID)
    if (isRegistered(package.getPackageID())) {
        errorMessage = "package already registered.";
        return false;
    }

    // store the package if both validation checks passed
    packages.push_back(package);
    errorMessage.clear();
    return true;
}

// read-only access to all registered packages
const vector<Package>& PackageRegistry::getPackages() const {
    return packages;
}

// Return the index of a package with a matching ID, if it exists. Returns -1 otherwise. 
int PackageRegistry::getIndex(string id) const {
    for (int i = 0; i < packages.size(); i++) {
        if (packages[i].getPackageID().compare(id) == 0) return i;
    }
    return -1;
}

// Update the delivery status of a registered package.
bool PackageRegistry::updatePackageStatus(
    const string& packageID,
    const string& newStatus,
    string& errorMessage
) {

    // failed deliveries must be recorded through the delivery attempt process
    if (newStatus == "Delivery Failed") {
        errorMessage = "failed deliveries require a recorded delivery attempt.";
        return false;
    }

    // Find the package by its tracking ID.
    int index = getIndex(packageID);

    if (index == -1) {
        errorMessage = "package not found.";
        return false;
    }

    // Failed and cancelled deliveries cannot use regular status updates.
    string currentStatus = packages[index].getCurrentStatus().getStatusMessage();

    if (currentStatus == "Delivery Failed" || currentStatus == "Cancelled") {
        errorMessage = "package cannot be updated through regular status updates due to a previous failed delivery.";
        return false;
    }

    // Only allow valid delivery statuses.
    if (!isValidDeliveryStatus(newStatus)) {
        errorMessage = "invalid delivery status.";
        return false;
    }

    // Create a status object and set its timestamp to the current time.
    Status status(newStatus, "");
    status.setTime();

    // Save the updated status in the package's history.
    packages[index].updateStatus(status);

    errorMessage.clear();
    return true;

}


// record failed delivery attempt and update package's status
bool PackageRegistry::recordFailedDelivery(
    const string& packageID,
    const string& driverID,
    const string& failureReason,
    string& errorMessage,
    std::chrono::system_clock::time_point attemptTime
) {
    int index = getIndex(packageID);

    if (index == -1) {
        errorMessage = "package not found.";
        return false;
    }

    // provide a reason for failed delivery
    if (isBlank(failureReason)) {
        errorMessage = "failure reason is required.";
        return false;
    }

    Package& package = packages[index];

    // only packages that were assigned for delivery can be marked as failed delivery attempt
    string currentStatus = package.getCurrentStatus().getStatusMessage();

    if (currentStatus != "Assigned" &&
        currentStatus != "Out for Delivery") {
        errorMessage = "package is not currently assigned for delivery.";
        return false;
    }

    int attemptID = static_cast<int>(package.getDeliveryAttempts().size()) + 1;

    DeliveryAttempt attempt(
        attemptID,
        packageID,
        driverID,
        attemptTime,
        false,
        failureReason
    );

    std::time_t time = std::chrono::system_clock::to_time_t(attemptTime);
    Status status("Delivery Failed", std::ctime(&time));

    package.addDeliveryAttempt(attempt);
    package.updateStatus(status);

    errorMessage.clear();
    return true;
}



// resolve failed delivery by either reattempting or cancelling the package
bool PackageRegistry::resolveFailedDelivery(
    const string& packageID,
    const string& newStatus,
    string& errorMessage
) {
    int index = getIndex(packageID);

    if (index == -1) {
        errorMessage = "package not found.";
        return false;
    }

    Package& package = packages[index];

    // only failed deliveries can be resolved.
    if (package.getCurrentStatus().getStatusMessage() != "Delivery Failed") {
        errorMessage = "package does not have a failed delivery.";
        return false;
    }

    // A failed delivery can either be reattempted or cancelled
    if (newStatus != "Assigned" && newStatus != "Cancelled") {
        errorMessage = "invalid failed delivery resolution.";
        return false;
    }

    std::time_t time = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now()
    );

    Status status(newStatus, std::ctime(&time));
    package.updateStatus(status);

    errorMessage.clear();
    return true;
}

