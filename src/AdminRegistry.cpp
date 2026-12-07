#include "AdminRegistry.h"

using std::string;
using std::vector;

AdminRegistry::AdminRegistry(
    vector<Admin>& admins
) {
    this->admins = admins;
}
AdminRegistry::AdminRegistry() {}

// Returns a reference of all admins. 
const vector<Admin>& AdminRegistry::getAdmins() const {return admins;}

// Find if an admin has a given id and returns the index of that admin if they exist. Otherwise, returns -1. 
int AdminRegistry::getAdmin(const string& adminID) const { 
    for (int i = 0; i < admins.size(); i++) {
        if (admins[i].getAdminID().compare(adminID) == 0) return i;
    }
    return -1; 
}

// Returns a boolean verifying if a admin with a given id already exists. 
bool AdminRegistry::isRegistered(const string& adminID) const {
    return getAdmin(adminID) != -1;
}

// Registers a new admin into the system if their info is valid and is not a repeat ID. 
bool AdminRegistry::registerAdmin(const Admin& admin, string& errorMessage) {
    if (!admin.isValid()) {
        errorMessage = "Admin could not be created, invalid id.";
        return false;
    }

    if (isRegistered(admin.getAdminID())) {
        errorMessage = "An employee with a matching ID already exists.";
        return false; 
    }

    admins.push_back(admin);
    errorMessage = "Admin successfully registered.";
    return true; 
}

// Changes the role of an admin to be the opposite role. 
bool AdminRegistry::changeAdminRoles(const string& adminID, string& errorMessage) {
    int index = getAdmin(adminID);
    if (index == -1) {
        errorMessage = "Admin could not be found.";
        return false; 
    }
    admins[index].changeRoles();
    errorMessage = "Employee role successfully modified. This employee is now ";
    if (admins[index].getIsSystemAdmin()) errorMessage += "a system administrator.";
    else errorMessage += "an administrator.";
    return true; 
}