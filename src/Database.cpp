#include "Database.h"

#include <sqlite3.h>

#include <filesystem>

namespace {

const char* schema = R"sql(
BEGIN IMMEDIATE;

CREATE TABLE IF NOT EXISTS employees (
    employee_id TEXT PRIMARY KEY NOT NULL,
    role TEXT NOT NULL CHECK (
        role IN ('driver', 'administrator', 'system_administrator')
    ),
    delivery_city TEXT,
    delivery_state TEXT,
    departure_hour INTEGER,
    departure_minute INTEGER,
    CHECK (
        (role = 'driver'
            AND delivery_city IS NOT NULL
            AND delivery_state IS NOT NULL
            AND departure_hour IS NOT NULL
            AND departure_hour BETWEEN 0 AND 23
            AND departure_minute IS NOT NULL
            AND departure_minute BETWEEN 0 AND 59)
        OR
        (role != 'driver'
            AND delivery_city IS NULL
            AND delivery_state IS NULL
            AND departure_hour IS NULL
            AND departure_minute IS NULL)
    )
);

CREATE TABLE IF NOT EXISTS packages (
    package_id TEXT PRIMARY KEY NOT NULL,
    recipient TEXT NOT NULL,
    destination_address TEXT NOT NULL,
    destination_apartment TEXT NOT NULL,
    destination_city TEXT NOT NULL,
    destination_state TEXT NOT NULL,
    destination_zip_code TEXT NOT NULL,
    weight REAL NOT NULL CHECK (weight > 0),
    requires_signature INTEGER NOT NULL CHECK (requires_signature IN (0, 1)),
    is_fragile INTEGER NOT NULL CHECK (is_fragile IN (0, 1)),
    initial_location_address TEXT NOT NULL,
    initial_location_apartment TEXT NOT NULL,
    initial_location_city TEXT NOT NULL,
    initial_location_state TEXT NOT NULL,
    initial_location_zip_code TEXT NOT NULL,
    intake_time_utc_ms INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS package_dimensions (
    package_id TEXT NOT NULL,
    dimension_index INTEGER NOT NULL CHECK (dimension_index >= 0),
    value REAL NOT NULL CHECK (value > 0),
    PRIMARY KEY (package_id, dimension_index),
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS package_status_history (
    history_id INTEGER PRIMARY KEY,
    package_id TEXT NOT NULL,
    sequence_number INTEGER NOT NULL CHECK (sequence_number >= 0),
    status_message TEXT NOT NULL,
    date_and_time TEXT NOT NULL,
    UNIQUE (package_id, sequence_number),
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS package_location_history (
    history_id INTEGER PRIMARY KEY,
    package_id TEXT NOT NULL,
    sequence_number INTEGER NOT NULL CHECK (sequence_number >= 0),
    address TEXT NOT NULL,
    apartment TEXT NOT NULL,
    city TEXT NOT NULL,
    state TEXT NOT NULL,
    zip_code TEXT NOT NULL,
    UNIQUE (package_id, sequence_number),
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS delivery_attempts (
    history_id INTEGER PRIMARY KEY,
    attempt_id INTEGER NOT NULL,
    package_id TEXT NOT NULL,
    driver_id TEXT NOT NULL,
    attempt_time_utc_ms INTEGER NOT NULL,
    successful INTEGER NOT NULL CHECK (successful IN (0, 1)),
    failure_reason TEXT NOT NULL,
    UNIQUE (package_id, attempt_id),
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE,
    FOREIGN KEY (driver_id) REFERENCES employees(employee_id)
);

CREATE TABLE IF NOT EXISTS assignments (
    assignment_id INTEGER PRIMARY KEY,
    package_id TEXT NOT NULL,
    driver_id TEXT NOT NULL,
    departure_time_utc_ms INTEGER NOT NULL,
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE,
    FOREIGN KEY (driver_id) REFERENCES employees(employee_id)
);

CREATE INDEX IF NOT EXISTS assignments_by_driver
    ON assignments (driver_id, departure_time_utc_ms);

COMMIT;
)sql";

}

Database::Database(const std::string& filename) : filename(filename) {
}

Database::~Database() {
    if (connection != nullptr) {
        sqlite3_close(connection);
    }
}

bool Database::initialize(std::string& errorMessage) {
    if (connection == nullptr) {
        const std::filesystem::path databasePath(filename);
        const std::string filenameString = databasePath.string();
        if (filenameString != ":memory:" &&
            filenameString.find("file:") != 0 &&
            databasePath.has_parent_path()) {
            std::error_code filesystemError;
            std::filesystem::create_directories(
                databasePath.parent_path(), filesystemError
            );
            if (filesystemError) {
                errorMessage = "could not create database directory '" +
                    databasePath.parent_path().string() + "': " +
                    filesystemError.message();
                return false;
            }
        }

        int result = sqlite3_open_v2(
            filename.c_str(),
            &connection,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
            nullptr
        );

        if (result == SQLITE_OK) {
            result = sqlite3_busy_timeout(connection, 5000);
        }

        if (result != SQLITE_OK) {
            errorMessage = connection != nullptr
                ? sqlite3_errmsg(connection)
                : sqlite3_errstr(result);
            if (connection != nullptr) {
                sqlite3_close(connection);
                connection = nullptr;
            }
            return false;
        }
    }

    char* sqliteError = nullptr;
    int result = sqlite3_exec(
        connection,
        "PRAGMA foreign_keys = ON;",
        nullptr,
        nullptr,
        &sqliteError
    );

    if (result == SQLITE_OK) {
        result = sqlite3_exec(connection, schema, nullptr, nullptr, &sqliteError);
    }

    if (result == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        result = sqlite3_prepare_v2(
            connection,
            "PRAGMA table_info(delivery_attempts);",
            -1,
            &statement,
            nullptr
        );
        bool hasHistoryID = false;
        if (result == SQLITE_OK) {
            while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
                const auto* name = sqlite3_column_text(statement, 1);
                if (name != nullptr &&
                    std::string(reinterpret_cast<const char*>(name)) ==
                        "history_id") {
                    hasHistoryID = true;
                }
            }
            if (result == SQLITE_DONE) result = SQLITE_OK;
        }
        sqlite3_finalize(statement);

        if (result == SQLITE_OK && !hasHistoryID) {
            const char* migration = R"sql(
BEGIN IMMEDIATE;
ALTER TABLE delivery_attempts RENAME TO delivery_attempts_legacy;
CREATE TABLE delivery_attempts (
    history_id INTEGER PRIMARY KEY,
    attempt_id INTEGER NOT NULL,
    package_id TEXT NOT NULL,
    driver_id TEXT NOT NULL,
    attempt_time_utc_ms INTEGER NOT NULL,
    successful INTEGER NOT NULL CHECK (successful IN (0, 1)),
    failure_reason TEXT NOT NULL,
    UNIQUE (package_id, attempt_id),
    FOREIGN KEY (package_id) REFERENCES packages(package_id) ON DELETE CASCADE,
    FOREIGN KEY (driver_id) REFERENCES employees(employee_id)
);
INSERT INTO delivery_attempts
    (attempt_id, package_id, driver_id, attempt_time_utc_ms, successful,
     failure_reason)
SELECT attempt_id, package_id, driver_id, attempt_time_utc_ms, successful,
       failure_reason
FROM delivery_attempts_legacy;
DROP TABLE delivery_attempts_legacy;
COMMIT;
)sql";
            result = sqlite3_exec(
                connection, migration, nullptr, nullptr, &sqliteError
            );
        }
    }

    if (result != SQLITE_OK) {
        errorMessage = sqliteError != nullptr
            ? sqliteError
            : sqlite3_errmsg(connection);
        sqlite3_free(sqliteError);
        sqlite3_exec(connection, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }

    sqlite3_free(sqliteError);
    errorMessage.clear();
    return true;
}
