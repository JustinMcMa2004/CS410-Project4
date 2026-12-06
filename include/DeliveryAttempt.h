#ifndef DELIVERY_ATTEMPT_H
#define DELIVERY_ATTEMPT_H

#include <string>
#include <chrono>

using std::string;

class DeliveryAttempt {
private:
    int attemptID;
    string packageID;
    string driverID;
    std::chrono::system_clock::time_point attemptTime;
    bool successful;
    string failureReason;

public:
    DeliveryAttempt(
        int attemptID,
        const string& packageID,
        const string& driverID,
        std::chrono::system_clock::time_point attemptTime,
        bool successful,
        const string& failureReason
    );

    int getAttemptID() const;
    string getPackageID() const;
    string getDriverID() const;
    std::chrono::system_clock::time_point getAttemptTime() const;
    bool isSuccessful() const;
    string getFailureReason() const;
};

#endif