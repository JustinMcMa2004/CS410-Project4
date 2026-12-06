#ifndef ADMIN_REGISTRY_H
#define ADMIN_REGISTRY_H

#include <string>
#include <vector>
#include "Admin.h"

using std::string;
using std::vector;

class AdminRegistry {
private: 
    vector<Admin> admins;
public:
    AdminRegistry(
        vector<Admin>& admins 
    );
    AdminRegistry();

// Returns a reference of all admins. 
const vector<Admin>& getAdmins() const;

// Accessor
int getAdmin(const string&) const; 

// Verifies if admin exists. 
bool isRegistered(const string&) const;
// Registers new admin.
bool registerAdmin(const Admin&, string&);

// Changes an admin to the opposite admin role. 
bool changeAdminRoles(const string&, string&); 

};

#endif