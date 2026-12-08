#ifndef DATABASE_H
#define DATABASE_H

#include <string>

struct sqlite3;

class Database {
public:
    explicit Database(const std::string& filename);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Opens the database and creates the schema if it does not already exist.
    bool initialize(std::string& errorMessage);

private:
    friend class DatabaseManager;

    std::string filename;
    sqlite3* connection = nullptr;
};

#endif
