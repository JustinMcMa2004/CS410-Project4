#include "DeliveryAttempt.h"

DeliveryAttempt::DeliveryAttempt(
    int attemptID,
    const string& packageID,
    const string& driverID,
    std::chrono::system_clock::time_point attemptTime,
    bool successful,
    const string& failureReason
) : attemptID(attemptID),
    packageID(packageID),
    driverID(driverID),
    attemptTime(attemptTime),
    successful(successful),
    failureReason(failureReason) {
}

int DeliveryAttempt::getAttemptID() const {
    return attemptID;
}

string DeliveryAttempt::getPackageID() const {
    return packageID;
}

string DeliveryAttempt::getDriverID() const {
    return driverID;
}

// date and time of delivery attempt
std::chrono::system_clock::time_point DeliveryAttempt::getAttemptTime() const {
    return attemptTime;
}

// will return whether the delivery was successful, or the reason if it failed
bool DeliveryAttempt::isSuccessful() const {
    return successful;
}

string DeliveryAttempt::getFailureReason() const {
    return failureReason;
}