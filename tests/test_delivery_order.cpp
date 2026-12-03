
#include <gtest/gtest.h>
#include "DriverAssignmentManager.h"
#include "Driver.h"
#include "Location.h"
#include <chrono>
#include <ctime>

/*
Tests assigned package viewing and delivery order.

Covers driver validation, empty assignments, driver-specific
package lists, ZIP code sorting, stable ordering, departure
scheduling, delivered package exclusion, and status preservation.
*/

// Creates a fixed local date and time for testing delivery schedules.
static std::chrono::system_clock::time_point makeTestTime(
    int day, int hour, int minute
) {
    std::tm time = {};
    time.tm_year = 2026 - 1900;
    time.tm_mon = 0;
    time.tm_mday = day;
    time.tm_hour = hour;
    time.tm_min = minute;
    time.tm_isdst = -1;

    return std::chrono::system_clock::from_time_t(std::mktime(&time));
}


// Registers a ready package and assigns it to an available driver.
static bool registerAndAssign(
    PackageRegistry& registry,
    DriverAssignmentManager& manager,
    const std::string& packageID,
    const std::string& city,
    const std::string& zipCode,
    std::chrono::system_clock::time_point assignmentTime
) {
    Location destination("123 Main St", "", city, "MA", zipCode);

    Package package(
        "John Smith",
        destination,
        packageID,
        {10, 8, 6},
        5.0,
        destination,
        false,
        false,
        makeTestTime(15, 8, 0)
    );

    package.updateStatus(Status("Ready to be Delivered", "Test time"));

    std::string errorMessage;

    if (!registry.registerPackage(package, errorMessage)) {
        return false;
    }

    return manager.assignPackage(
        packageID, errorMessage, assignmentTime
    );
}


// A registered driver should be found by their ID.
TEST(DeliveryOrderTest, DriverExists) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    EXPECT_TRUE(manager.hasDriver("D001"));
}


// An unregistered driver ID should not be found.
TEST(DeliveryOrderTest, DriverNotFound) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    EXPECT_FALSE(manager.hasDriver("D999"));
}


// A driver without assigned packages should receive an empty list.
TEST(DeliveryOrderTest, NoAssignedPackages) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    EXPECT_TRUE(manager.getAssignedPackages("D001").empty());
}


// Only packages assigned to the requested driver should be returned.
TEST(DeliveryOrderTest, ReturnsOnlyAssignedPackages) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));
    ASSERT_TRUE(manager.addDriver(
        Driver("D002", "Cambridge", "MA", 11, 0)
    ));

    auto testTime = makeTestTime(15, 9, 0);

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02125", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Cambridge", "02139", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG003", "Boston", "02118", testTime
    ));

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 2u);
    EXPECT_EQ(assignedPackages[0].driverID, "D001");
    EXPECT_EQ(assignedPackages[1].driverID, "D001");
    EXPECT_EQ(assignedPackages[0].packageID, "PKG003");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG001");
}


// Packages should be sorted by destination ZIP code.
TEST(DeliveryOrderTest, SortsByZipCode) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    auto testTime = makeTestTime(15, 9, 0);

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02127", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Boston", "02118", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG003", "Boston", "02125", testTime
    ));

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 3u);
    EXPECT_EQ(assignedPackages[0].packageID, "PKG002");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG003");
    EXPECT_EQ(assignedPackages[2].packageID, "PKG001");

    EXPECT_EQ(manager.getAssignments()[0].packageID, "PKG001");
    EXPECT_EQ(manager.getAssignments()[1].packageID, "PKG002");
    EXPECT_EQ(manager.getAssignments()[2].packageID, "PKG003");
}


// Packages with the same ZIP code should retain their assignment order.
TEST(DeliveryOrderTest, PreservesOrderForSameZipCode) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    auto testTime = makeTestTime(15, 9, 0);

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG003", "Boston", "02125", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Boston", "02118", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02125", testTime
    ));

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 3u);
    EXPECT_EQ(assignedPackages[0].packageID, "PKG002");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG003");
    EXPECT_EQ(assignedPackages[2].packageID, "PKG001");
}


// Earlier departure schedules should appear before later schedules.
TEST(DeliveryOrderTest, SortsByDepartureTime) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02118",
        makeTestTime(15, 12, 0)
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Boston", "02127",
        makeTestTime(15, 9, 0)
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG003", "Boston", "02125",
        makeTestTime(15, 9, 0)
    ));

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 3u);

    EXPECT_EQ(assignedPackages[0].packageID, "PKG003");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG002");
    EXPECT_EQ(assignedPackages[2].packageID, "PKG001");

    EXPECT_EQ(
        assignedPackages[0].departureTime,
        makeTestTime(15, 11, 0)
    );
    EXPECT_EQ(
        assignedPackages[1].departureTime,
        makeTestTime(15, 11, 0)
    );
    EXPECT_EQ(
        assignedPackages[2].departureTime,
        makeTestTime(16, 11, 0)
    );
}


// Delivered packages should be excluded from the delivery order.
TEST(DeliveryOrderTest, ExcludesDeliveredPackages) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    auto testTime = makeTestTime(15, 9, 0);

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02118", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Boston", "02125", testTime
    ));

    std::string errorMessage;

    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG001", "Delivered", errorMessage
    ));

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 1u);
    EXPECT_EQ(assignedPackages[0].packageID, "PKG002");

    // Both assignment records should still exist.
    EXPECT_EQ(manager.getAssignments().size(), 2u);

    ASSERT_TRUE(registry.updatePackageStatus(
        "PKG002", "Delivered", errorMessage
    ));

    EXPECT_TRUE(manager.getAssignedPackages("D001").empty());
}


// Viewing the delivery order should not modify package statuses or histories.
TEST(DeliveryOrderTest, DoesNotModifyPackageStatusHistory) {
    PackageRegistry registry;
    DriverAssignmentManager manager(registry);

    ASSERT_TRUE(manager.addDriver(
        Driver("D001", "Boston", "MA", 11, 0)
    ));

    auto testTime = makeTestTime(15, 9, 0);

    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG001", "Boston", "02127", testTime
    ));
    ASSERT_TRUE(registerAndAssign(
        registry, manager, "PKG002", "Boston", "02118", testTime
    ));

    const auto packagesBefore = registry.getPackages();

    auto assignedPackages = manager.getAssignedPackages("D001");

    ASSERT_EQ(assignedPackages.size(), 2u);
    EXPECT_EQ(assignedPackages[0].packageID, "PKG002");
    EXPECT_EQ(assignedPackages[1].packageID, "PKG001");

    const auto& packagesAfter = registry.getPackages();

    ASSERT_EQ(packagesBefore.size(), packagesAfter.size());

    for (size_t i = 0; i < packagesBefore.size(); i++) {
        const auto& before = packagesBefore[i];
        const auto& after = packagesAfter[i];

        EXPECT_EQ(
            before.getCurrentStatus().getStatusMessage(),
            after.getCurrentStatus().getStatusMessage()
        );
        EXPECT_EQ(
            before.getCurrentStatus().getDateAndTime(),
            after.getCurrentStatus().getDateAndTime()
        );

        const auto historyBefore = before.getStatusHistory();
        const auto historyAfter = after.getStatusHistory();

        ASSERT_EQ(historyBefore.size(), historyAfter.size());

        for (size_t j = 0; j < historyBefore.size(); j++) {
            EXPECT_EQ(
                historyBefore[j].getStatusMessage(),
                historyAfter[j].getStatusMessage()
            );
            EXPECT_EQ(
                historyBefore[j].getDateAndTime(),
                historyAfter[j].getDateAndTime()
            );
        }
    }
}
