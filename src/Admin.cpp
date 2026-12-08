#include "Admin.h"
#include "isBlank.h"

using std::string; 

Admin::Admin(
    const string& adminID,
    bool isSystemAdmin
) {
    this->adminID = adminID;
    this->isSystemAdmin = isSystemAdmin;
}

// Accessors
string Admin::getAdminID() const {return adminID;}
bool Admin::getIsSystemAdmin() const {return isSystemAdmin;}

// Mutator
void Admin::changeRoles() {isSystemAdmin = !isSystemAdmin;}

// Checks if the admin is valid by verifying that the id is not blank. 
bool Admin::isValid() const {return !isBlank(adminID);}

// Accesses the inforation of an admin and returns it in a string.
string Admin::getInformation() const {
    string message = "================================\n";
    message += "       Employee Information\n";
    message += "================================\n";
    message += "ID: ";
    message += adminID;
    message += "\nRole: ";
    if (isSystemAdmin) message += "System administrator";
    else message += "Administrator";
    return message;
}
