#ifndef USER_STORAGE_H
#define USER_STORAGE_H

#include "../models/User.h"

#define FILE_USERS "data/users.bin"
#define MAX_USERS  1000

class UserStorage {
public:
    static int add        (User& u);
    static int readAll    (User out[], int max);
    static int findById   (int id, User& out);
    static int findByEmail(const char* email, User& out);
    static int update     (int id, const User& u);
    static int count      ();
private:
    static int writeAll   (const User all[], int n);
};

#endif