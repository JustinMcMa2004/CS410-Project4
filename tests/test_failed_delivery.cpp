
#include <gtest/gtest.h>
#include "PackageRegistry.h"
#include "DriverAssignmentManager.h"
#include <chrono>
#include <ctime>

// Provides a registered package and assigned driver for delivery tests.
class FailedDeliveryTest : public ::testing::Test {
protected:
    PackageRegistry registry;
    DriverAssignmentManager manager{registry};
    std::string errorMessage;

    // Creates a fixed date and time for delivery tests.
    std::chrono::system_clock::time_point makeTestTime(
        int day, int hour, int minute
    ) {
        std::tm time{};
        time.tm_year = 126; // 2026
        time.tm_mon = 0;    // January
        time.tm_mday = day;
        time.tm_hour = hour;
        time.tm_min = minute;
        time.tm_isdst = -1;

        return std::chrono::system_clock::from_time_t(std::mktime(&time));
    }

    // Returns a valid attempt time after the scheduled departure.
    std::chrono::system_clock::time_point getValidAttemptTime() const {
        return manager.getAssignments()[0].departureTime
            + std::chrono::minutes(30);
    }

    // Records a failed delivery for the fixture's assigned package.
    bool recordFailure(const std::string& reason) {
        return manager.recordFailedDelivery(
            "PKG001", "D001", reason, errorMessage, getValidAttemptTime()
        );
    }

    void SetUp() override {
        auto intakeTime = makeTestTime(15, 8, 0);
        Location destination("100 Main St", "", "Boston", "MA", "02118");

        Package package(
            "John Smith", destination, "PKG001",
            {5.0, 6.0, 7.0}, 10.0, destination,
            false, false, intakeTime
        );

        ASSERT_TRUE(registry.registerPackage(package, errorMessage));
        ASSERT_TRUE(registry.updatePackageStatus(
            "PKG001", "Ready to be Delivered", errorMessage
        ));
        ASSERT_TRUE(manager.addDriver(Driver("D001", "Boston", "MA", 9, 0)));
        ASSERT_TRUE(manager.assignPackage("PKG001", errorMessage, intakeTime));
    }
};


/*

TESTS

- Recording and displaying failed deliveries
- Rejecting empty or blank failure reasons
- Rejecting incorrect drivers and unassigned packages
- Rejecting duplicate failed deliveries
- Reattempting failed deliveries
- Recording multiple failed attempts
- Cancelling failed deliveries
- Preventing invalid status updates
- Recording failures before scheduled departure
- Rescheduling after the latest failed attempt
- Rejecting unknown packages
- Rejecting resolutions without a failed delivery
- Recording failures while out for delivery
- Rejecting failures after successful delivery
- Maintaining delivery order after rescheduling
- Reassigning failed deliveries to the best available driver

*/

// Verifies that a failed delivery is recorded and displayed correctly.
TEST_F(FailedDeliveryTest, RecordsAndDisplaysFailedDelivery) {
    auto attemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Recipient unavailable"));

    const Package& package = registry.getPackages()[0];
    const auto& attempts = package.getDeliveryAttempts();

    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Delivery Failed");
    ASSERT_EQ(attempts.size(), 1u);
    EXPECT_EQ(attempts[0].getAttemptID(), 1);
    EXPECT_EQ(attempts[0].getPackageID(), "PKG001");
    EXPECT_EQ(attempts[0].getDriverID(), "D001");
    EXPECT_EQ(attempts[0].getAttemptTime(), attemptTime);
    EXPECT_EQ(attempts[0].getFailureReason(), "Recipient unavailable");
    EXPECT_FALSE(attempts[0].isSuccessful());

    // Verify that the attempt details appear in the delivery history.
    std::string info = package.getPackageInfo();
    std::time_t time = std::chrono::system_clock::to_time_t(attemptTime);
    auto section = info.find("DELIVERY ATTEMPT HISTORY");

    ASSERT_NE(section, std::string::npos);
    EXPECT_NE(info.find("Attempt #1", section), std::string::npos);
    EXPECT_NE(info.find("Driver ID: D001", section), std::string::npos);
    EXPECT_NE(info.find("Result: Failed", section), std::string::npos);
    EXPECT_NE(info.find("Failure Reason: Recipient unavailable", section),
              std::string::npos);
    EXPECT_NE(info.find(std::ctime(&time), section), std::string::npos);
}

// Verifies that empty and whitespace-only failure reasons are rejected.
TEST_F(FailedDeliveryTest, RejectsInvalidFailureReason) {
    EXPECT_FALSE(recordFailure(""));
    EXPECT_EQ(errorMessage, "failure reason is required.");

    EXPECT_FALSE(recordFailure("   "));
    EXPECT_EQ(errorMessage, "failure reason is required.");

    const Package& package = registry.getPackages()[0];
    EXPECT_TRUE(package.getDeliveryAttempts().empty());
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");
}

// Verifies that only the assigned driver can record a failed delivery.
TEST_F(FailedDeliveryTest, RejectsIncorrectDriver) {
    ASSERT_TRUE(manager.addDriver(Driver("D002", "Boston", "MA", 10, 0)));

    EXPECT_FALSE(manager.recordFailedDelivery(
        "PKG001", "D002", "Recipient unavailable",
        errorMessage, getValidAttemptTime()
    ));
    EXPECT_EQ(errorMessage, "package is not assigned to this driver.");

    const Package& package = registry.getPackages()[0];
    EXPECT_TRUE(package.getDeliveryAttempts().empty());
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");
}

// Verifies that unassigned packages cannot record failed deliveries.
TEST_F(FailedDeliveryTest, RejectsUnassignedPackage) {
    Location destination("200 Main St", "", "Boston", "MA", "02118");
    Package package(
        "Jane Smith", destination, "PKG002",
        {5.0, 6.0, 7.0}, 10.0, destination,
        false, false, makeTestTime(15, 8, 0)
    );

    ASSERT_TRUE(registry.registerPackage(package, errorMessage));
    EXPECT_FALSE(manager.recordFailedDelivery(
        "PKG002", "D001", "Recipient unavailable",
        errorMessage, getValidAttemptTime()
    ));
    EXPECT_EQ(errorMessage, "package has not been assigned.");
    EXPECT_TRUE(registry.getPackages()[1].getDeliveryAttempts().empty());
    EXPECT_EQ(registry.getPackages()[1].getCurrentStatus().getStatusMessage(),
              "Registered");
}

// Prevents duplicate failed attempts before resolution.
TEST_F(FailedDeliveryTest, RejectsDuplicateFailedDelivery) {
    ASSERT_TRUE(recordFailure("Recipient unavailable"));
    EXPECT_FALSE(recordFailure("Incorrect address"));
    EXPECT_EQ(errorMessage, "package is not currently assigned for delivery.");

    const Package& package = registry.getPackages()[0];
    const auto& attempts = package.getDeliveryAttempts();

    ASSERT_EQ(attempts.size(), 1u);
    EXPECT_EQ(attempts[0].getFailureReason(), "Recipient unavailable");
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Delivery Failed");
}

// Verifies that a failed delivery can be rescheduled.
TEST_F(FailedDeliveryTest, ReattemptsFailedDelivery) {
    auto attemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Recipient unavailable"));
    EXPECT_TRUE(manager.getAssignedPackages("D001").empty());

    ASSERT_TRUE(manager.reattemptDelivery("PKG001", errorMessage, attemptTime));

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");
    EXPECT_EQ(package.getDeliveryAttempts().size(), 1u);

    // Verify that the existing assignment is rescheduled.
    ASSERT_EQ(manager.getAssignments().size(), 1u);
    EXPECT_EQ(manager.getAssignments()[0].driverID, "D001");
    EXPECT_EQ(manager.getAssignments()[0].departureTime, makeTestTime(16, 9, 0));
    EXPECT_EQ(manager.getAssignedPackages("D001").size(), 1u);
}

// Verifies that multiple failed attempts are preserved in the history.
TEST_F(FailedDeliveryTest, RecordsMultipleFailedAttempts) {
    auto firstAttemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Recipient unavailable"));
    ASSERT_TRUE(manager.reattemptDelivery(
        "PKG001", errorMessage, firstAttemptTime
    ));

    auto secondAttemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Unable to access building"));

    const auto& attempts = registry.getPackages()[0].getDeliveryAttempts();

    ASSERT_EQ(attempts.size(), 2u);
    EXPECT_EQ(attempts[0].getAttemptID(), 1);
    EXPECT_EQ(attempts[0].getFailureReason(), "Recipient unavailable");
    EXPECT_EQ(attempts[0].getAttemptTime(), firstAttemptTime);
    EXPECT_EQ(attempts[1].getAttemptID(), 2);
    EXPECT_EQ(attempts[1].getFailureReason(), "Unable to access building");
    EXPECT_EQ(attempts[1].getAttemptTime(), secondAttemptTime);
    EXPECT_GT(secondAttemptTime, firstAttemptTime);
}

// Verifies cancellation and prevents further delivery operations.
TEST_F(FailedDeliveryTest, CancelsFailedDelivery) {
    auto attemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Incorrect address"));
    ASSERT_TRUE(manager.cancelDelivery("PKG001", errorMessage));

    // Cancelled deliveries cannot be reattempted, updated, or reassigned.
    EXPECT_FALSE(manager.reattemptDelivery("PKG001", errorMessage, attemptTime));
    EXPECT_EQ(errorMessage, "package does not have a failed delivery.");

    EXPECT_FALSE(registry.updatePackageStatus(
        "PKG001", "Out for Delivery", errorMessage
    ));
    EXPECT_EQ(errorMessage,
              "package cannot be updated through regular status updates due to a previous failed delivery.");

    EXPECT_FALSE(manager.assignPackage("PKG001", errorMessage, attemptTime));
    EXPECT_EQ(errorMessage, "package already assigned.");

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Cancelled");
    EXPECT_EQ(package.getDeliveryAttempts().size(), 1u);
    EXPECT_EQ(manager.getAssignments().size(), 1u);
    EXPECT_TRUE(manager.getAssignedPackages("D001").empty());
}

// Prevents regular status updates from bypassing failure reason validation.
TEST_F(FailedDeliveryTest, RejectsDirectFailedStatusUpdate) {
    EXPECT_FALSE(registry.updatePackageStatus(
        "PKG001", "Delivery Failed", errorMessage
    ));
    EXPECT_EQ(errorMessage,
              "failed deliveries require a recorded delivery attempt.");

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");
    EXPECT_TRUE(package.getDeliveryAttempts().empty());
}

// Prevents failed deliveries from bypassing the resolution process.
TEST_F(FailedDeliveryTest, RejectsStatusUpdateAfterFailure) {
    ASSERT_TRUE(recordFailure("Recipient unavailable"));

    EXPECT_FALSE(registry.updatePackageStatus(
        "PKG001", "Delivered", errorMessage
    ));
    EXPECT_EQ(errorMessage,
              "package cannot be updated through regular status updates due to a previous failed delivery.");

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Delivery Failed");
    EXPECT_EQ(package.getDeliveryAttempts().size(), 1u);
}

// Verifies that failed deliveries can be recorded before departure.
TEST_F(FailedDeliveryTest, AcceptsFailureBeforeDeparture) {
    auto attemptTime = manager.getAssignments()[0].departureTime
        - std::chrono::minutes(30);

    ASSERT_TRUE(manager.recordFailedDelivery(
        "PKG001", "D001", "Driver unavailable",
        errorMessage, attemptTime
    ));

    const Package& package = registry.getPackages()[0];

    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(),
              "Delivery Failed");

    const auto& attempts = package.getDeliveryAttempts();

    ASSERT_EQ(attempts.size(), 1u);
    EXPECT_EQ(attempts[0].getAttemptTime(), attemptTime);
}

// Verifies that rescheduling considers the most recent failed attempt.
TEST_F(FailedDeliveryTest, ReschedulesAfterLatestFailedAttempt) {
    auto originalDeparture = manager.getAssignments()[0].departureTime;
    auto attemptTime = originalDeparture + std::chrono::hours(25);

    ASSERT_TRUE(manager.recordFailedDelivery(
        "PKG001", "D001", "Recipient unavailable", errorMessage, attemptTime
    ));
    ASSERT_TRUE(manager.reattemptDelivery(
        "PKG001", errorMessage, originalDeparture
    ));

    EXPECT_GT(manager.getAssignments()[0].departureTime, attemptTime);
    EXPECT_EQ(manager.getAssignments()[0].departureTime, makeTestTime(17, 9, 0));
    EXPECT_EQ(registry.getPackages()[0].getDeliveryAttempts().size(), 1u);
    EXPECT_EQ(registry.getPackages()[0].getCurrentStatus().getStatusMessage(),
              "Assigned");
}

// Verifies that failed delivery operations reject unknown packages.
TEST_F(FailedDeliveryTest, RejectsUnknownPackage) {
    auto attemptTime = getValidAttemptTime();

    EXPECT_FALSE(manager.recordFailedDelivery(
        "UNKNOWN", "D001", "Recipient unavailable", errorMessage, attemptTime
    ));
    EXPECT_EQ(errorMessage, "package not found.");

    EXPECT_FALSE(manager.reattemptDelivery("UNKNOWN", errorMessage, attemptTime));
    EXPECT_EQ(errorMessage, "package not found.");

    EXPECT_FALSE(manager.cancelDelivery("UNKNOWN", errorMessage));
    EXPECT_EQ(errorMessage, "package not found.");
}

// Prevents resolution of packages that have not failed.
TEST_F(FailedDeliveryTest, RejectsResolutionWithoutFailure) {
    auto originalDeparture = manager.getAssignments()[0].departureTime;

    EXPECT_FALSE(manager.reattemptDelivery(
        "PKG001", errorMessage, getValidAttemptTime()
    ));
    EXPECT_EQ(errorMessage, "package does not have a failed delivery.");

    EXPECT_FALSE(manager.cancelDelivery("PKG001", errorMessage));
    EXPECT_EQ(errorMessage, "package does not have a failed delivery.");

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");
    EXPECT_TRUE(package.getDeliveryAttempts().empty());
    EXPECT_EQ(manager.getAssignments()[0].departureTime, originalDeparture);
}

// Verifies that an out-for-delivery package can record a failed attempt.
TEST_F(FailedDeliveryTest, RecordsFailureWhileOutForDelivery) {
    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG001", "Out for Delivery", errorMessage
    ));
    ASSERT_TRUE(recordFailure("Recipient unavailable"));

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Delivery Failed");
    EXPECT_EQ(package.getDeliveryAttempts().size(), 1u);
}

// Verifies that delivered packages cannot record failed attempts.
TEST_F(FailedDeliveryTest, RejectsFailureAfterDelivery) {
    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG001", "Out for Delivery", errorMessage
    ));
    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG001", "Delivered", errorMessage
    ));

    EXPECT_FALSE(recordFailure("Recipient unavailable"));
    EXPECT_EQ(errorMessage, "package is not currently assigned for delivery.");

    const Package& package = registry.getPackages()[0];
    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Delivered");
    EXPECT_TRUE(package.getDeliveryAttempts().empty());
}

// Verifies that rescheduled packages appear in the correct delivery order.
TEST_F(FailedDeliveryTest, MaintainsDeliveryOrderAfterReattempt) {
    auto intakeTime = makeTestTime(15, 8, 0);
    Location destination("200 Main St", "", "Boston", "MA", "02119");

    Package package(
        "Jane Smith", destination, "PKG002",
        {5.0, 6.0, 7.0}, 10.0, destination,
        false, false, intakeTime
    );

    // Register and assign a second package to the same driver.
    ASSERT_TRUE(registry.registerPackage(package, errorMessage));
    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG002", "Ready to be Delivered", errorMessage
    ));
    ASSERT_TRUE(manager.assignPackage("PKG002", errorMessage, intakeTime));

    const auto originalOrder = manager.getAssignedPackages("D001");
    ASSERT_EQ(originalOrder.size(), 2u);
    EXPECT_EQ(originalOrder[0].packageID, "PKG001");
    EXPECT_EQ(originalOrder[1].packageID, "PKG002");

    // Record a failure and reschedule the first package.
    auto attemptTime = getValidAttemptTime();
    ASSERT_TRUE(recordFailure("Recipient unavailable"));
    ASSERT_TRUE(manager.reattemptDelivery("PKG001", errorMessage, attemptTime));

    const auto assignedPackages = manager.getAssignedPackages("D001");
    ASSERT_EQ(assignedPackages.size(), 2u);
    EXPECT_EQ(assignedPackages[0].packageID, "PKG002");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG001");
}


// Verifies that a failed delivery is reassigned to the best available driver.
TEST_F(FailedDeliveryTest, ReassignsToBetterDriver) {
    ASSERT_TRUE(manager.addDriver(
        Driver("D002", "Boston", "MA", 11, 0)
    ));

    auto attemptTime = getValidAttemptTime();

    ASSERT_TRUE(manager.recordFailedDelivery(
        "PKG001", "D001", "Driver unavailable",
        errorMessage, attemptTime
    ));

    ASSERT_TRUE(manager.reattemptDelivery(
        "PKG001", errorMessage, attemptTime
    ));

    // Verify the package is reassigned to the better driver.
    const auto& assignments = manager.getAssignments();

    ASSERT_EQ(assignments.size(), 1u);
    EXPECT_EQ(assignments[0].driverID, "D002");
    EXPECT_EQ(assignments[0].departureTime, makeTestTime(15, 11, 0));

    // Verify the original failed attempt is preserved.
    const Package& package = registry.getPackages()[0];

    EXPECT_EQ(package.getCurrentStatus().getStatusMessage(), "Assigned");

    const auto& attempts = package.getDeliveryAttempts();

    ASSERT_EQ(attempts.size(), 1u);
    EXPECT_EQ(attempts[0].getDriverID(), "D001");

    // Verify the package appears in the correct driver's delivery list.
    EXPECT_TRUE(manager.getAssignedPackages("D001").empty());
    EXPECT_EQ(manager.getAssignedPackages("D002").size(), 1u);
}