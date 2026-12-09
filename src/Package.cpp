
#include "Package.h"
#include "isBlank.h"
#include <iostream>
#include <chrono>
#include <ctime>

using std::string;
using std::vector;

Package::Package(
    const string& recipient,
    const Location& destination,
    const string& packageID,
    const vector<double>& dimensions,
    double weight,
    const Location& initialLocation,
    bool requiresSignature,
    bool isFragile,
    std::chrono::system_clock::time_point intakeTime
    ) : destination(destination), initialLocation(initialLocation) {
        this->recipient = recipient;
        this->packageID = packageID;
        this->dimensions = dimensions;
        this->weight = weight;
        this->requiresSignature = requiresSignature;
        this->isFragile = isFragile;

        this->intakeTime = intakeTime;
        std::time_t currentTime = std::chrono::system_clock::to_time_t(intakeTime);
        string currentTimeString = ctime(&currentTime);
        statusHistory.push_back(Status("Registered", currentTimeString));
        locationHistory.push_back(initialLocation);
}

bool Package::isValid() const {
    return !isBlank(recipient) && 
            destination.isValid() &&
            !isBlank(packageID) &&
            dimensions.size() == 3 &&
            dimensions[0] > 0 &&
            dimensions[1] > 0 &&
            dimensions[2] > 0 &&
            weight > 0;
}

string Package::getPackageID() const {
    return packageID;
}

string Package::getRecipient() const {
    return recipient;
}

const vector<double>& Package::getDimensions() const {
    return dimensions;
}

double Package::getWeight() const {
    return weight;
}

bool Package::getRequiresSignature() const {
    return requiresSignature;
}

bool Package::getIsFragile() const {
    return isFragile;
}

Location Package::getInitialLocation() const {
    return initialLocation;
}

std::chrono::system_clock::time_point Package::getIntakeTime() const {
    return intakeTime;
}

Status Package::getCurrentStatus() const {
    // back returns the last element of a vector, and since new statuses are appended to history, the last element should represent the current status
    return statusHistory.back(); 
}

vector<Status> Package::getStatusHistory() const {
    return statusHistory;
}

Location Package::getCurrentLocation() const {
    // back returns the last element of a vector, and since new statuses are appended to history, the last element should represent the current status
    return locationHistory.back(); 
}

Location Package::getDestination() const {
    return destination;
}


vector<Location> Package::getLocationHistory() const {
    return locationHistory;
}

void Package::updateStatus(const Status& status){
    statusHistory.push_back(status);
}

void Package::addLocation(const Location& location) {
    locationHistory.push_back(location);
}


// records a new delivery attempt in the package's history of delivery attempts
void Package::addDeliveryAttempt(const DeliveryAttempt& attempt) {
    deliveryAttempts.push_back(attempt);
}

// return the package's delivery attempt history
const vector<DeliveryAttempt>& Package::getDeliveryAttempts() const {
    return deliveryAttempts;
}

void Package::restorePersistedHistory(
    const vector<Status>& statuses,
    const vector<Location>& locations,
    const vector<DeliveryAttempt>& attempts
) {
    statusHistory = statuses;
    locationHistory = locations;
    deliveryAttempts = attempts;
}


string Package::getPackageInfo() const {
    // Main Package Info
    string message = "================================\n";
    message += "        PACKAGE INFORMATION\n";
    message += "================================\n";
    message += "Recipient: " + recipient + "\n";
    message += "Destination: " + destination.getLocation() + "\n";
    message += "ID: " + packageID + "\n";
    std::time_t intake = std::chrono::system_clock::to_time_t(intakeTime);
    message += "Intake Time: " + string(std::ctime(&intake));
    message += "Length x Width x Height (inches): "
        + std::to_string(dimensions[0])
        + " x " + std::to_string(dimensions[1])
        + " x " + std::to_string(dimensions[2]) + "\n";
    message += "Weight (pounds): " + std::to_string(weight) + "\n";
    message += requiresSignature
        ? "Requires Signature?: Yes\n"
        : "Requires Signature?: No\n";
    message += isFragile
        ? "Is Fragile?: Yes\n"
        : "Is Fragile?: No\n";

    // Current delivery status
    message += "\n================================\n";
    message += "       CURRENT DELIVERY STATUS\n";
    message += "================================\n";
    if (!locationHistory.empty()) {
        message += "Current Location: "
            + locationHistory.back().getLocation() + "\n";
    }
    else {
        message += "Current Location: Not yet available\n";
    }
    if (!statusHistory.empty()) {
        message += "Status: "
            + statusHistory.back().getStatusMessage() + "\n";

        message += "Time: "
            + statusHistory.back().getDateAndTime() + "\n";
    }
    else {
        message += "Status: Not yet available\n";
    }
    message += "Delivered?: ";
    message += isDelivered() ? "Yes\n" : "No\n";
    // Complete status history
    message += "\n================================\n";
    message += "          STATUS HISTORY\n";
    message += "================================\n";

    if (!statusHistory.empty()) {
        for (size_t i = 0; i < statusHistory.size(); i++) {
            message += std::to_string(i + 1) + ". "
                + statusHistory[i].getStatusMessage() + "\n";

            message += "   Time: "
                + statusHistory[i].getDateAndTime() + "\n";
        }
    }
    else {
        message += "No status history recorded.\n";
    }

    // Complete location history
    message += "\n================================\n";
    message += "         LOCATION HISTORY\n";
    message += "================================\n";

    if (!locationHistory.empty()) {
        for (size_t i = 0; i < locationHistory.size(); i++) {
            message += std::to_string(i + 1) + ". "
                + locationHistory[i].getLocation() + "\n";
        }
    }
    else {
        message += "No location history recorded.\n";
    }

    // Complete delivery attempt history
    message += "\n================================\n";
    message += "      DELIVERY ATTEMPT HISTORY\n";
    message += "================================\n";

    if (deliveryAttempts.empty()) {
        message += "No delivery attempts recorded.\n";
    }
    else {
        for (const DeliveryAttempt& attempt : deliveryAttempts) {
            message += "Attempt #" + std::to_string(attempt.getAttemptID()) + "\n";
            message += "   Driver ID: " + attempt.getDriverID() + "\n";

            std::time_t time = std::chrono::system_clock::to_time_t(
                attempt.getAttemptTime()
            );

            message += "   Time: " + string(std::ctime(&time));

            message += attempt.isSuccessful()
                ? "   Result: Successful\n"
                : "   Result: Failed\n";

            if (!attempt.isSuccessful()) {
                message += "   Failure Reason: " + attempt.getFailureReason() + "\n";
            }
        }
    }


    return message;
}

bool Package::isDelivered() const {
    if (statusHistory.size() > 0) { 
        return statusHistory[statusHistory.size() - 1].getStatusMessage() == "Delivered";
    }
    return false;
}