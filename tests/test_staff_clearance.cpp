/* 
Test checks if

1. If new admins can be registered into the system.
2. If no employes with the same ID can be added. 
3. If admins can be properly searched in their registry. 
4. If any adimin's clearance level is properly changed upon function call. 
5. If the correct information is diaplyed when an employee is searched for. 
6. If a delivery driver can only see their assigned packages rather than the entire system. 

*/

#include <gtest/gtest.h>
#include "PackageRegistry.h"
#include "AdminRegistry.h"
#include "DriverAssignmentManager.h"
#include <chrono>
#include <ctime>

// Test that new admins can be registered into the system. 
TEST(StaffClearanceTest, RegisterAdmins) {
    AdminRegistry adminRegistry;
    std::string errorMessage;
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0002", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0003", false), errorMessage));
}

// Test that no repeat IDs can be added. 
TEST(StaffClearanceTest, NoRepeatIDs) {
    PackageRegistry registry;
    AdminRegistry adminRegistry;
    DriverAssignmentManager manager(registry);
    std::string errorMessage;
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0002", false), errorMessage));
    EXPECT_FALSE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_FALSE(adminRegistry.registerAdmin(Admin("AS0001", false), errorMessage));
    EXPECT_FALSE(adminRegistry.registerAdmin(Admin("AS0002", true), errorMessage));
    EXPECT_FALSE(adminRegistry.registerAdmin(Admin("AS0002", false), errorMessage));
    if (adminRegistry.getAdmin("AS0001") == -1) manager.addDriver(Driver("AS0001", "Boston", "MA", 8, 0));
    EXPECT_EQ(manager.getDrivers().size(), 0);
}

// Test that the correct admins can be searched in AdminRegistry. 
TEST(StaffClearanceTest, ProperSearch) {
    AdminRegistry adminRegistry;
    std::string errorMessage; 
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0002", false), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0003", true), errorMessage));
    EXPECT_EQ(adminRegistry.getAdmin("AS0001"), 0);
    EXPECT_EQ(adminRegistry.getAdmin("AS0002"), 1);
    EXPECT_EQ(adminRegistry.getAdmin("AS0003"), 2);
    EXPECT_EQ(adminRegistry.getAdmin("AS0004"), -1);
}

// Test that admins have the correct clearance level after it has been modified. 
TEST(StaffClearanceTest, ChangeStaffClearance) {
    AdminRegistry adminRegistry;
    std::string errorMessage; 
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0002", false), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0003", true), errorMessage));
    adminRegistry.changeAdminRoles("AS0001", errorMessage);
    adminRegistry.changeAdminRoles("AS0002", errorMessage);
    adminRegistry.changeAdminRoles("AS0003", errorMessage);
    EXPECT_FALSE(adminRegistry.getAdmins()[0].getisSystemAdmin());
    EXPECT_TRUE(adminRegistry.getAdmins()[1].getisSystemAdmin());
    EXPECT_FALSE(adminRegistry.getAdmins()[2].getisSystemAdmin());
}

// Test that the proper information is displayed when an employee is searched for. 
TEST(StaffClearanceTest, ProperDisplayInformation) {
    PackageRegistry registry;
    AdminRegistry adminRegistry;
    DriverAssignmentManager manager(registry);
    std::string errorMessage;
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0001", true), errorMessage));
    EXPECT_TRUE(adminRegistry.registerAdmin(Admin("AS0002", false), errorMessage));
    manager.addDriver(Driver("D00001", "Boston", "MA", 8, 0));
    std::string correctText = "================================\n";
    correctText += "       Employee Information\n";
    correctText += "================================\n";
    correctText += "ID: ";
    correctText += "AS0001";
    correctText += "\nRole: ";
    correctText += "System administrator";
    std::string text = adminRegistry.getAdmins()[0].getInformation();
    EXPECT_EQ(correctText, text);
    correctText = "================================\n";
    correctText += "       Employee Information\n";
    correctText += "================================\n";
    correctText += "ID: ";
    correctText += "AS0002";
    correctText += "\nRole: ";
    correctText += "Administrator";
    text = adminRegistry.getAdmins()[1].getInformation();
    EXPECT_EQ(correctText, text);
    correctText = "================================\n";
    correctText += "       Employee Information\n";
    correctText += "================================\n";
    correctText += "ID: ";
    correctText += "D00001";
    correctText += "\nRole: Delivery driver";
    correctText += "\nDelivery state: ";
    correctText += "MA";
    correctText += "\nDelivery city: ";
    correctText += "Boston";
    correctText += "\nDeparture time: ";
    correctText += "08:00";
    text = manager.getDrivers()[0].getInformation();
    EXPECT_EQ(correctText, text);
}

// Test that delivery drivers can only see the packages assigned to themselves. 
TEST(StaffClearanceTest, LimitedVisibility) {
    PackageRegistry registry;
    AdminRegistry adminRegistry;
    DriverAssignmentManager manager(registry);
    std::string errorMessage;
    Location testLocation = Location("123 Main Street", "3B", "Boston", "MA", "02125");
    registry.registerPackage(Package("Bob", testLocation, "PK0001", {10.0, 5.0, 4.0}, 2.5, testLocation), errorMessage);
    registry.registerPackage(Package("Bob", testLocation, "PK0002", {10.0, 5.0, 4.0}, 2.5, testLocation), errorMessage);
    manager.addDriver(Driver("D00001", "Boston", "MA", 8, 0));
    vector<DriverAssignment> viewableAssignments;
    viewableAssignments.push_back({"PK0001", "D00001", std::chrono::system_clock::now()});
    std::string targetID = "PK0001"; 
    int index = -1; 
    for (DriverAssignment assignment : viewableAssignments) {
        if (assignment.packageID == targetID) {
            index = registry.getIndex(targetID);
            std::string message;
            if (index == -1) message = "Invalid Tracking ID or Package does not exist.";
            else message = registry.getPackages()[index].getPackageInfo();
            std::cout << message << std::endl;
            break;
        }
    }
    EXPECT_EQ(index, 0);
    targetID = "PK0002";
    index = -1; 
        for (DriverAssignment assignment : viewableAssignments) {
        if (assignment.packageID == targetID) {
            index = registry.getIndex(targetID);
            std::string message;
            if (index == -1) message = "Invalid Tracking ID or Package does not exist.";
            else message = registry.getPackages()[index].getPackageInfo();
            std::cout << message << std::endl;
            break;
        }
    }
}