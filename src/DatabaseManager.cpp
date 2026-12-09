#include "DatabaseManager.h"

#include "AdminRegistry.h"
#include "DriverAssignmentManager.h"
#include "Location.h"
#include "PackageRegistry.h"

#include <sqlite3.h>

#include <chrono>
#include <memory>
#include <vector>

namespace {

using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

bool prepare(
    sqlite3* connection,
    const char* sql,
    Statement& statement,
    std::string& errorMessage
) {
    sqlite3_stmt* rawStatement = nullptr;
    const int result = sqlite3_prepare_v2(
        connection, sql, -1, &rawStatement, nullptr
    );
    if (result != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }

    statement.reset(rawStatement);
    return true;
}

bool execute(
    sqlite3* connection,
    sqlite3_stmt* statement,
    std::string& errorMessage
) {
    if (sqlite3_step(statement) != SQLITE_DONE) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

bool bindText(
    sqlite3* connection,
    sqlite3_stmt* statement,
    int index,
    const std::string& value,
    std::string& errorMessage
) {
    if (sqlite3_bind_text(
            statement, index, value.c_str(),
            static_cast<int>(value.size()), SQLITE_TRANSIENT
        ) != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

bool bindInt(
    sqlite3* connection,
    sqlite3_stmt* statement,
    int index,
    int value,
    std::string& errorMessage
) {
    if (sqlite3_bind_int(statement, index, value) != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

bool bindInt64(
    sqlite3* connection,
    sqlite3_stmt* statement,
    int index,
    sqlite3_int64 value,
    std::string& errorMessage
) {
    if (sqlite3_bind_int64(statement, index, value) != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

bool bindDouble(
    sqlite3* connection,
    sqlite3_stmt* statement,
    int index,
    double value,
    std::string& errorMessage
) {
    if (sqlite3_bind_double(statement, index, value) != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

bool reset(
    sqlite3* connection,
    sqlite3_stmt* statement,
    std::string& errorMessage
) {
    if (sqlite3_reset(statement) != SQLITE_OK ||
        sqlite3_clear_bindings(statement) != SQLITE_OK) {
        errorMessage = sqlite3_errmsg(connection);
        return false;
    }
    return true;
}

std::string columnText(sqlite3_stmt* statement, int column) {
    const auto* value = sqlite3_column_text(statement, column);
    return value == nullptr
        ? std::string()
        : reinterpret_cast<const char*>(value);
}

std::chrono::system_clock::time_point fromUtcMilliseconds(
    sqlite3_int64 milliseconds
) {
    return std::chrono::system_clock::time_point(
        std::chrono::milliseconds(milliseconds)
    );
}

sqlite3_int64 toUtcMilliseconds(
    std::chrono::system_clock::time_point timestamp
) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()
    ).count();
}

bool nextRow(sqlite3* connection, sqlite3_stmt* statement, bool& hasRow,
             std::string& errorMessage) {
    const int result = sqlite3_step(statement);
    if (result == SQLITE_ROW) {
        hasRow = true;
        return true;
    }
    if (result == SQLITE_DONE) {
        hasRow = false;
        return true;
    }
    errorMessage = sqlite3_errmsg(connection);
    return false;
}

}

DatabaseManager::DatabaseManager(const std::string& filename)
    : database(filename) {
}

bool DatabaseManager::initialize(std::string& errorMessage) {
    return database.initialize(errorMessage);
}

bool DatabaseManager::appendLocation(
    const std::string& packageID,
    const Location& location,
    std::string& errorMessage
) {
    errorMessage.clear();
    sqlite3* connection = database.connection;
    if (connection == nullptr) {
        errorMessage = "database is not initialized.";
        return false;
    }
    if (!location.isValid()) {
        errorMessage = "location is missing required address information.";
        return false;
    }

    char* sqliteError = nullptr;
    if (sqlite3_exec(connection, "BEGIN IMMEDIATE;", nullptr, nullptr,
                      &sqliteError) != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        return false;
    }

    const auto fail = [&]() {
        sqlite3_exec(connection, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    };

    Statement statement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO package_location_history "
            "(package_id, sequence_number, address, apartment, city, state, "
            "zip_code) VALUES (?, "
            "(SELECT COALESCE(MAX(sequence_number) + 1, 0) "
            "FROM package_location_history WHERE package_id = ?), "
            "?, ?, ?, ?, ?);",
            statement, errorMessage
        ) ||
        !bindText(connection, statement.get(), 1, packageID, errorMessage) ||
        !bindText(connection, statement.get(), 2, packageID, errorMessage) ||
        !bindText(connection, statement.get(), 3, location.getAddress(),
                  errorMessage) ||
        !bindText(connection, statement.get(), 4, location.getApartment(),
                  errorMessage) ||
        !bindText(connection, statement.get(), 5, location.getCity(),
                  errorMessage) ||
        !bindText(connection, statement.get(), 6, location.getState(),
                  errorMessage) ||
        !bindText(connection, statement.get(), 7, location.getZipCode(),
                  errorMessage) ||
        !execute(connection, statement.get(), errorMessage)) {
        return fail();
    }

    if (sqlite3_exec(connection, "COMMIT;", nullptr, nullptr,
                     &sqliteError) != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        return fail();
    }
    sqlite3_free(sqliteError);
    return true;
}

bool DatabaseManager::saveAll(
    const PackageRegistry& packageRegistry,
    const DriverAssignmentManager& assignmentManager,
    const AdminRegistry& adminRegistry,
    std::string& errorMessage
) {
    errorMessage.clear();
    sqlite3* connection = database.connection;
    if (connection == nullptr) {
        errorMessage = "database is not initialized.";
        return false;
    }

    char* sqliteError = nullptr;
    if (sqlite3_exec(connection, "BEGIN IMMEDIATE;", nullptr, nullptr,
                     &sqliteError) != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        return false;
    }

    const auto fail = [&]() {
        sqlite3_exec(connection, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    };

    if (sqlite3_exec(
            connection,
            "DELETE FROM assignments;"
            "DELETE FROM packages;"
            "DELETE FROM employees;",
            nullptr, nullptr, &sqliteError
        ) != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        return fail();
    }
    sqlite3_free(sqliteError);
    sqliteError = nullptr;

    Statement employeeStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO employees (employee_id, role, delivery_city, "
            "delivery_state, departure_hour, departure_minute) "
            "VALUES (?, ?, ?, ?, ?, ?);",
            employeeStatement, errorMessage
        )) {
        return fail();
    }

    for (const Driver& driver : assignmentManager.getDrivers()) {
        if (!bindText(connection, employeeStatement.get(), 1,
                      driver.getDriverID(), errorMessage) ||
            !bindText(connection, employeeStatement.get(), 2, "driver",
                      errorMessage) ||
            !bindText(connection, employeeStatement.get(), 3,
                      driver.getDeliveryCity(), errorMessage) ||
            !bindText(connection, employeeStatement.get(), 4,
                      driver.getDeliveryState(), errorMessage) ||
            !bindInt(connection, employeeStatement.get(), 5,
                     driver.getDepartureHour(), errorMessage) ||
            !bindInt(connection, employeeStatement.get(), 6,
                     driver.getDepartureMinute(), errorMessage) ||
            !execute(connection, employeeStatement.get(), errorMessage) ||
            !reset(connection, employeeStatement.get(), errorMessage)) {
            return fail();
        }
    }

    for (const Admin& admin : adminRegistry.getAdmins()) {
        if (!bindText(connection, employeeStatement.get(), 1,
                      admin.getAdminID(), errorMessage) ||
            !bindText(
                connection, employeeStatement.get(), 2,
                admin.getIsSystemAdmin()
                    ? "system_administrator"
                    : "administrator",
                errorMessage
            ) ||
            sqlite3_bind_null(employeeStatement.get(), 3) != SQLITE_OK ||
            sqlite3_bind_null(employeeStatement.get(), 4) != SQLITE_OK ||
            sqlite3_bind_null(employeeStatement.get(), 5) != SQLITE_OK ||
            sqlite3_bind_null(employeeStatement.get(), 6) != SQLITE_OK) {
            if (errorMessage.empty()) errorMessage = sqlite3_errmsg(connection);
            return fail();
        }
        if (!execute(connection, employeeStatement.get(), errorMessage) ||
            !reset(connection, employeeStatement.get(), errorMessage)) {
            return fail();
        }
    }

    Statement packageStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO packages (package_id, recipient, destination_address, "
            "destination_apartment, destination_city, destination_state, "
            "destination_zip_code, weight, requires_signature, is_fragile, "
            "initial_location_address, initial_location_apartment, "
            "initial_location_city, initial_location_state, "
            "initial_location_zip_code, intake_time_utc_ms) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            packageStatement, errorMessage
        )) {
        return fail();
    }

    Statement dimensionStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO package_dimensions "
            "(package_id, dimension_index, value) VALUES (?, ?, ?);",
            dimensionStatement, errorMessage
        )) {
        return fail();
    }

    Statement statusStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO package_status_history "
            "(package_id, sequence_number, status_message, date_and_time) "
            "VALUES (?, ?, ?, ?);",
            statusStatement, errorMessage
        )) {
        return fail();
    }

    Statement locationStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO package_location_history "
            "(package_id, sequence_number, address, apartment, city, state, "
            "zip_code) VALUES (?, ?, ?, ?, ?, ?, ?);",
            locationStatement, errorMessage
        )) {
        return fail();
    }

    Statement attemptStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO delivery_attempts "
            "(attempt_id, package_id, driver_id, attempt_time_utc_ms, "
            "successful, failure_reason) VALUES (?, ?, ?, ?, ?, ?);",
            attemptStatement, errorMessage
        )) {
        return fail();
    }

    for (const Package& package : packageRegistry.getPackages()) {
        const Location destination = package.getDestination();
        const Location initial = package.getInitialLocation();
        const int signature = package.getRequiresSignature() ? 1 : 0;
        const int fragile = package.getIsFragile() ? 1 : 0;

        if (!bindText(connection, packageStatement.get(), 1,
                      package.getPackageID(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 2,
                      package.getRecipient(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 3,
                      destination.getAddress(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 4,
                      destination.getApartment(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 5,
                      destination.getCity(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 6,
                      destination.getState(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 7,
                      destination.getZipCode(), errorMessage) ||
            !bindDouble(connection, packageStatement.get(), 8,
                        package.getWeight(), errorMessage) ||
            !bindInt(connection, packageStatement.get(), 9,
                     signature, errorMessage) ||
            !bindInt(connection, packageStatement.get(), 10,
                     fragile, errorMessage) ||
            !bindText(connection, packageStatement.get(), 11,
                      initial.getAddress(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 12,
                      initial.getApartment(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 13,
                      initial.getCity(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 14,
                      initial.getState(), errorMessage) ||
            !bindText(connection, packageStatement.get(), 15,
                      initial.getZipCode(), errorMessage) ||
            !bindInt64(
                connection, packageStatement.get(), 16,
                toUtcMilliseconds(package.getIntakeTime()), errorMessage
            ) ||
            !execute(connection, packageStatement.get(), errorMessage) ||
            !reset(connection, packageStatement.get(), errorMessage)) {
            return fail();
        }

        const auto& dimensions = package.getDimensions();
        for (std::size_t index = 0; index < dimensions.size(); ++index) {
            if (!bindText(connection, dimensionStatement.get(), 1,
                          package.getPackageID(), errorMessage) ||
                !bindInt(connection, dimensionStatement.get(), 2,
                         static_cast<int>(index), errorMessage) ||
                !bindDouble(connection, dimensionStatement.get(), 3,
                            dimensions[index], errorMessage) ||
                !execute(connection, dimensionStatement.get(), errorMessage) ||
                !reset(connection, dimensionStatement.get(), errorMessage)) {
                return fail();
            }
        }

        const auto statuses = package.getStatusHistory();
        for (std::size_t index = 0; index < statuses.size(); ++index) {
            if (!bindText(connection, statusStatement.get(), 1,
                          package.getPackageID(), errorMessage) ||
                !bindInt(connection, statusStatement.get(), 2,
                         static_cast<int>(index), errorMessage) ||
                !bindText(connection, statusStatement.get(), 3,
                          statuses[index].getStatusMessage(), errorMessage) ||
                !bindText(connection, statusStatement.get(), 4,
                          statuses[index].getDateAndTime(), errorMessage) ||
                !execute(connection, statusStatement.get(), errorMessage) ||
                !reset(connection, statusStatement.get(), errorMessage)) {
                return fail();
            }
        }

        const auto locations = package.getLocationHistory();
        for (std::size_t index = 0; index < locations.size(); ++index) {
            const Location& location = locations[index];
            if (!bindText(connection, locationStatement.get(), 1,
                          package.getPackageID(), errorMessage) ||
                !bindInt(connection, locationStatement.get(), 2,
                         static_cast<int>(index), errorMessage) ||
                !bindText(connection, locationStatement.get(), 3,
                          location.getAddress(), errorMessage) ||
                !bindText(connection, locationStatement.get(), 4,
                          location.getApartment(), errorMessage) ||
                !bindText(connection, locationStatement.get(), 5,
                          location.getCity(), errorMessage) ||
                !bindText(connection, locationStatement.get(), 6,
                          location.getState(), errorMessage) ||
                !bindText(connection, locationStatement.get(), 7,
                          location.getZipCode(), errorMessage) ||
                !execute(connection, locationStatement.get(), errorMessage) ||
                !reset(connection, locationStatement.get(), errorMessage)) {
                return fail();
            }
        }

        for (const DeliveryAttempt& attempt : package.getDeliveryAttempts()) {
            if (attempt.getPackageID() != package.getPackageID()) {
                errorMessage = "delivery attempt belongs to a different package.";
                return fail();
            }
            if (!bindInt(connection, attemptStatement.get(), 1,
                         attempt.getAttemptID(), errorMessage) ||
                !bindText(connection, attemptStatement.get(), 2,
                          attempt.getPackageID(), errorMessage) ||
                !bindText(connection, attemptStatement.get(), 3,
                          attempt.getDriverID(), errorMessage) ||
                !bindInt64(
                    connection, attemptStatement.get(), 4,
                    toUtcMilliseconds(attempt.getAttemptTime()), errorMessage
                ) ||
                !bindInt(connection, attemptStatement.get(), 5,
                         attempt.isSuccessful() ? 1 : 0, errorMessage) ||
                !bindText(connection, attemptStatement.get(), 6,
                          attempt.getFailureReason(), errorMessage) ||
                !execute(connection, attemptStatement.get(), errorMessage) ||
                !reset(connection, attemptStatement.get(), errorMessage)) {
                return fail();
            }
        }
    }

    Statement assignmentStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "INSERT INTO assignments "
            "(package_id, driver_id, departure_time_utc_ms) "
            "VALUES (?, ?, ?);",
            assignmentStatement, errorMessage
        )) {
        return fail();
    }

    for (const DriverAssignment& assignment :
         assignmentManager.getAssignments()) {
        if (!bindText(connection, assignmentStatement.get(), 1,
                      assignment.packageID, errorMessage) ||
            !bindText(connection, assignmentStatement.get(), 2,
                      assignment.driverID, errorMessage) ||
            !bindInt64(
                connection, assignmentStatement.get(), 3,
                toUtcMilliseconds(assignment.departureTime), errorMessage
            ) ||
            !execute(connection, assignmentStatement.get(), errorMessage) ||
            !reset(connection, assignmentStatement.get(), errorMessage)) {
            return fail();
        }
    }

    if (sqlite3_exec(connection, "COMMIT;", nullptr, nullptr,
                     &sqliteError) != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        return fail();
    }
    sqlite3_free(sqliteError);
    errorMessage.clear();
    return true;
}

bool DatabaseManager::loadAll(
    PackageRegistry& packageRegistry,
    DriverAssignmentManager& assignmentManager,
    AdminRegistry& adminRegistry,
    std::string& errorMessage
) {
    errorMessage.clear();
    sqlite3* connection = database.connection;
    if (connection == nullptr) {
        errorMessage = "database is not initialized.";
        return false;
    }
    if (!packageRegistry.getPackages().empty() ||
        !assignmentManager.getDrivers().empty() ||
        !assignmentManager.getAssignments().empty() ||
        !adminRegistry.getAdmins().empty()) {
        errorMessage = "data can only be loaded into empty registries.";
        return false;
    }

    Statement employeeStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "SELECT employee_id, role, delivery_city, delivery_state, "
            "departure_hour, departure_minute FROM employees "
            "ORDER BY employee_id;",
            employeeStatement, errorMessage
        )) {
        return false;
    }

    bool hasRow = false;
    while (true) {
        if (!nextRow(connection, employeeStatement.get(), hasRow,
                     errorMessage)) {
            return false;
        }
        if (!hasRow) break;

        const std::string id = columnText(employeeStatement.get(), 0);
        const std::string role = columnText(employeeStatement.get(), 1);
        if (role == "driver") {
            Driver driver(
                id,
                columnText(employeeStatement.get(), 2),
                columnText(employeeStatement.get(), 3),
                sqlite3_column_int(employeeStatement.get(), 4),
                sqlite3_column_int(employeeStatement.get(), 5)
            );
            if (!assignmentManager.addDriver(driver)) {
                errorMessage = "could not restore driver " + id + ".";
                return false;
            }
        } else if (role == "administrator" ||
                   role == "system_administrator") {
            Admin admin(id, role == "system_administrator");
            if (!adminRegistry.registerAdmin(admin, errorMessage)) {
                errorMessage = "could not restore employee " + id + ": " +
                               errorMessage;
                return false;
            }
        } else {
            errorMessage = "database contains an unknown employee role.";
            return false;
        }
    }

    Statement packageStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "SELECT package_id, recipient, destination_address, "
            "destination_apartment, destination_city, destination_state, "
            "destination_zip_code, weight, requires_signature, is_fragile, "
            "initial_location_address, initial_location_apartment, "
            "initial_location_city, initial_location_state, "
            "initial_location_zip_code, intake_time_utc_ms "
            "FROM packages ORDER BY package_id;",
            packageStatement, errorMessage
        )) {
        return false;
    }

    while (true) {
        if (!nextRow(connection, packageStatement.get(), hasRow, errorMessage)) {
            return false;
        }
        if (!hasRow) break;

        const std::string packageID = columnText(packageStatement.get(), 0);
        const Location destination(
            columnText(packageStatement.get(), 2),
            columnText(packageStatement.get(), 3),
            columnText(packageStatement.get(), 4),
            columnText(packageStatement.get(), 5),
            columnText(packageStatement.get(), 6)
        );
        const Location initialLocation(
            columnText(packageStatement.get(), 10),
            columnText(packageStatement.get(), 11),
            columnText(packageStatement.get(), 12),
            columnText(packageStatement.get(), 13),
            columnText(packageStatement.get(), 14)
        );

        Statement dimensionStatement(nullptr, sqlite3_finalize);
        if (!prepare(
                connection,
                "SELECT dimension_index, value FROM package_dimensions "
                "WHERE package_id = ? ORDER BY dimension_index;",
                dimensionStatement, errorMessage
            ) ||
            !bindText(connection, dimensionStatement.get(), 1, packageID,
                      errorMessage)) {
            return false;
        }

        std::vector<double> dimensions;
        int expectedDimension = 0;
        while (true) {
            if (!nextRow(connection, dimensionStatement.get(), hasRow,
                         errorMessage)) {
                return false;
            }
            if (!hasRow) break;
            if (sqlite3_column_int(dimensionStatement.get(), 0) !=
                expectedDimension++) {
                errorMessage = "package dimensions are not in sequence for " +
                               packageID + ".";
                return false;
            }
            dimensions.push_back(sqlite3_column_double(
                dimensionStatement.get(), 1
            ));
        }

        Package package(
            columnText(packageStatement.get(), 1),
            destination,
            packageID,
            dimensions,
            sqlite3_column_double(packageStatement.get(), 7),
            initialLocation,
            sqlite3_column_int(packageStatement.get(), 8) != 0,
            sqlite3_column_int(packageStatement.get(), 9) != 0,
            fromUtcMilliseconds(sqlite3_column_int64(packageStatement.get(), 15))
        );

        Statement statusStatement(nullptr, sqlite3_finalize);
        if (!prepare(
                connection,
                "SELECT status_message, date_and_time "
                "FROM package_status_history WHERE package_id = ? "
                "ORDER BY sequence_number;",
                statusStatement, errorMessage
            ) ||
            !bindText(connection, statusStatement.get(), 1, packageID,
                      errorMessage)) {
            return false;
        }

        std::vector<Status> statuses;
        while (true) {
            if (!nextRow(connection, statusStatement.get(), hasRow,
                         errorMessage)) {
                return false;
            }
            if (!hasRow) break;
            statuses.emplace_back(
                columnText(statusStatement.get(), 0),
                columnText(statusStatement.get(), 1)
            );
        }

        Statement locationStatement(nullptr, sqlite3_finalize);
        if (!prepare(
                connection,
                "SELECT address, apartment, city, state, zip_code "
                "FROM package_location_history WHERE package_id = ? "
                "ORDER BY sequence_number;",
                locationStatement, errorMessage
            ) ||
            !bindText(connection, locationStatement.get(), 1, packageID,
                      errorMessage)) {
            return false;
        }

        std::vector<Location> locations;
        while (true) {
            if (!nextRow(connection, locationStatement.get(), hasRow,
                         errorMessage)) {
                return false;
            }
            if (!hasRow) break;
            locations.emplace_back(
                columnText(locationStatement.get(), 0),
                columnText(locationStatement.get(), 1),
                columnText(locationStatement.get(), 2),
                columnText(locationStatement.get(), 3),
                columnText(locationStatement.get(), 4)
            );
        }

        Statement attemptStatement(nullptr, sqlite3_finalize);
        if (!prepare(
                connection,
                "SELECT attempt_id, driver_id, attempt_time_utc_ms, "
                "successful, failure_reason FROM delivery_attempts "
                "WHERE package_id = ? ORDER BY attempt_id;",
                attemptStatement, errorMessage
            ) ||
            !bindText(connection, attemptStatement.get(), 1, packageID,
                      errorMessage)) {
            return false;
        }

        std::vector<DeliveryAttempt> attempts;
        while (true) {
            if (!nextRow(connection, attemptStatement.get(), hasRow,
                         errorMessage)) {
                return false;
            }
            if (!hasRow) break;
            attempts.emplace_back(
                sqlite3_column_int(attemptStatement.get(), 0),
                packageID,
                columnText(attemptStatement.get(), 1),
                fromUtcMilliseconds(
                    sqlite3_column_int64(attemptStatement.get(), 2)
                ),
                sqlite3_column_int(attemptStatement.get(), 3) != 0,
                columnText(attemptStatement.get(), 4)
            );
        }

        if (statuses.empty() || locations.empty()) {
            errorMessage = "package " + packageID +
                           " is missing required history records.";
            return false;
        }
        package.restorePersistedHistory(statuses, locations, attempts);

        std::string registrationError;
        if (!packageRegistry.registerPackage(package, registrationError)) {
            errorMessage = "could not restore package " + packageID + ": " +
                           registrationError;
            return false;
        }
    }

    Statement assignmentStatement(nullptr, sqlite3_finalize);
    if (!prepare(
            connection,
            "SELECT package_id, driver_id, departure_time_utc_ms "
            "FROM assignments ORDER BY assignment_id;",
            assignmentStatement, errorMessage
        )) {
        return false;
    }

    while (true) {
        if (!nextRow(connection, assignmentStatement.get(), hasRow,
                     errorMessage)) {
            return false;
        }
        if (!hasRow) break;

        DriverAssignment assignment{
            columnText(assignmentStatement.get(), 0),
            columnText(assignmentStatement.get(), 1),
            fromUtcMilliseconds(
                sqlite3_column_int64(assignmentStatement.get(), 2)
            )
        };
        if (!assignmentManager.restoreAssignment(assignment)) {
            errorMessage = "could not restore assignment for package " +
                           assignment.packageID + ".";
            return false;
        }
    }

    errorMessage.clear();
    return true;
}