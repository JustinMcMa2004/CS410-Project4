#include "AdminRegistry.h"
#include "DatabaseManager.h"
#include "DriverAssignmentManager.h"
#include "PackageRegistry.h"

#include <gtest/gtest.h>

#include <chrono>
#include <string>

TEST(DatabaseManagerTest, SavesAndRestoresApplicationData) {
    DatabaseManager database(":memory:");
    std::string errorMessage;
    ASSERT_TRUE(database.initialize(errorMessage)) << errorMessage;

    PackageRegistry packages;
    DriverAssignmentManager assignments(packages);
    AdminRegistry admins;

    ASSERT_TRUE(assignments.addDriver(
        Driver("D1", "Boston", "MA", 8, 30)
    ));
    ASSERT_TRUE(admins.registerAdmin(Admin("A1", true), errorMessage))
        << errorMessage;

    const auto intakeTime = std::chrono::system_clock::time_point(
        std::chrono::milliseconds(1700000000123)
    );
    const Location initialLocation(
        "Facility", "", "Boston", "MA", "02101"
    );
    const Location destination(
        "1 Main St", "2", "Boston", "MA", "02102"
    );
    Package package(
        "Recipient", destination, "P1", {10.0, 5.0, 4.0}, 2.5,
        initialLocation, true, true, intakeTime
    );
    package.addLocation(Location(
        "Sorting Center", "", "Boston", "MA", "02103"
    ));
    package.updateStatus(Status("In Transit", "2026-12-08 10:00:00 UTC"));
    ASSERT_TRUE(packages.registerPackage(package, errorMessage))
        << errorMessage;
    ASSERT_TRUE(packages.updatePackageStatus(
        "P1", "Ready to be Delivered", errorMessage
    )) << errorMessage;
    ASSERT_TRUE(assignments.assignPackage("P1", errorMessage, intakeTime))
        << errorMessage;
    ASSERT_TRUE(assignments.recordFailedDelivery(
        "P1", "D1", "No answer", errorMessage, intakeTime
    )) << errorMessage;
    Package secondPackage(
        "Second Recipient", destination, "P2", {3.0, 3.0, 3.0}, 1.0,
        initialLocation, false, false, intakeTime
    );
    secondPackage.addDeliveryAttempt(DeliveryAttempt(
        1, "P2", "D1", intakeTime, true, ""
    ));
    ASSERT_TRUE(packages.registerPackage(secondPackage, errorMessage))
        << errorMessage;

    ASSERT_TRUE(database.saveAll(
        packages, assignments, admins, errorMessage
    )) << errorMessage;
    ASSERT_TRUE(database.appendLocation(
        "P1",
        Location("Delivery Vehicle", "", "Boston", "MA", "02104"),
        errorMessage
    )) << errorMessage;

    PackageRegistry loadedPackages;
    DriverAssignmentManager loadedAssignments(loadedPackages);
    AdminRegistry loadedAdmins;
    ASSERT_TRUE(database.loadAll(
        loadedPackages, loadedAssignments, loadedAdmins, errorMessage
    )) << errorMessage;

    ASSERT_EQ(loadedPackages.getPackages().size(), 2);
    ASSERT_EQ(loadedAssignments.getDrivers().size(), 1);
    ASSERT_EQ(loadedAssignments.getAssignments().size(), 1);
    ASSERT_EQ(loadedAdmins.getAdmins().size(), 1);

    const Package& restored = loadedPackages.getPackages().front();
    EXPECT_EQ(restored.getRecipient(), "Recipient");
    EXPECT_EQ(restored.getPackageID(), "P1");
    EXPECT_EQ(restored.getDimensions(), (std::vector<double>{10.0, 5.0, 4.0}));
    EXPECT_DOUBLE_EQ(restored.getWeight(), 2.5);
    EXPECT_TRUE(restored.getRequiresSignature());
    EXPECT_TRUE(restored.getIsFragile());
    EXPECT_EQ(restored.getIntakeTime(), intakeTime);
    EXPECT_EQ(restored.getDestination().getApartment(), "2");
    EXPECT_EQ(restored.getCurrentLocation().getAddress(), "Delivery Vehicle");
    EXPECT_EQ(restored.getStatusHistory().size(), 5);
    EXPECT_EQ(restored.getLocationHistory().size(), 3);
    ASSERT_EQ(restored.getDeliveryAttempts().size(), 1);
    EXPECT_EQ(restored.getDeliveryAttempts().front().getFailureReason(),
              "No answer");
    EXPECT_TRUE(loadedAdmins.getAdmins().front().getIsSystemAdmin());
    ASSERT_EQ(
        loadedPackages.getPackages().at(1).getDeliveryAttempts().size(), 1
    );
    EXPECT_EQ(
        loadedPackages.getPackages().at(1)
            .getDeliveryAttempts().front().getAttemptID(),
        1
    );
}

TEST(DatabaseManagerTest, LoadRequiresEmptyRegistries) {
    DatabaseManager database(":memory:");
    std::string errorMessage;
    ASSERT_TRUE(database.initialize(errorMessage)) << errorMessage;

    PackageRegistry packages;
    DriverAssignmentManager assignments(packages);
    AdminRegistry admins;
    ASSERT_TRUE(admins.registerAdmin(Admin("A1", false), errorMessage))
        << errorMessage;

    EXPECT_FALSE(database.loadAll(
        packages, assignments, admins, errorMessage
    ));
    EXPECT_EQ(errorMessage, "data can only be loaded into empty registries.");
}
