#ifndef USER_SERVICE_H
#define USER_SERVICE_H

#include "../models/User.h"
#include "../models/DbResult.h"

class UserService {
public:
    static DbResult registerUser(const char* nick,
                                 const char* email,
                                 const char* pass);

    static DbResult login       (const char* email,
                                 const char* pass,
                                 User& out);

    static DbResult editProfile (int         user_id,
                                 const char* new_nick,
                                 const char* new_avatar);

    static bool     isAdmin     (const User& u);
};

#endif