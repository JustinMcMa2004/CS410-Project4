#ifndef ADMIN_H
#define ADMIN_H

#include <string>

using std::string;

class Admin {
private:
    string adminID;
    bool isSystemAdmin; // Determines if an admin can assign/modify roles. 
public: 
    Admin(
        const string& adminID,
        bool isSystemAdmin
    );

// Accessors
string getAdminID() const; 
bool getIsSystemAdmin() const;

// Mutator
void changeRoles();

// Checks if the admin is valid by verifying that the id is not blank. 
bool isValid() const;
// Accesses the inforation of an admin and returns it in a string.
string getInformation() const;
};

#endif