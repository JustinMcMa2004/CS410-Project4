#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include "Database.h"

#include <string>

class AdminRegistry;
class DriverAssignmentManager;
class Location;
class PackageRegistry;

class DatabaseManager {
public:
    explicit DatabaseManager(const std::string& filename = "data/delivery.db");

    // Opens the database and creates its tables if needed.
    bool initialize(std::string& errorMessage);

    // Replaces the persisted application state and restores it into empty registries.
    bool saveAll(
        const PackageRegistry& packages,
        const DriverAssignmentManager& assignments,
        const AdminRegistry& admins,
        std::string& errorMessage
    );
    bool loadAll(
        PackageRegistry& packages,
        DriverAssignmentManager& assignments,
        AdminRegistry& admins,
        std::string& errorMessage
    );
    bool appendLocation(
        const std::string& packageID,
        const Location& location,
        std::string& errorMessage
    );

private:
    Database database;
};

#endif
