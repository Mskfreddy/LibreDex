#include "UserService.h"
#include "storage/UserStorage.h"
#include <cstring>

DbResult UserService::registerUser(const char* nick,
                                    const char* email,
                                    const char* pass) {
    DbResult res = {0, 0, -1, ""};

    // Перевірка чи email вже зайнятий
    User existing;
    if (UserStorage::findByEmail(email, existing) == 0) {
        strcpy(res.error_msg, "Email вже зареєстрований");
        return res;
    }

    User u;
    u.id = 0;
    strncpy(u.nickname, nick,  49);   u.nickname[49]   = '\0';
    strncpy(u.email,    email, 254);  u.email[254]     = '\0';
    strncpy(u.password, pass,  254);  u.password[254]  = '\0';
    strcpy(u.role, "user");
    u.avatar[0] = '\0';

    int id = UserStorage::add(u);
    if (id < 0) {
        strcpy(res.error_msg, "Помилка запису у файл");
        return res;
    }

    res.success        = 1;
    res.last_insert_id = id;
    return res;
}

DbResult UserService::login(const char* email,
                             const char* pass,
                             User& out) {
    DbResult res = {0, 0, -1, ""};

    User found;
    if (UserStorage::findByEmail(email, found) == 0) {
        if (strcmp(found.password, pass) == 0) {
            out = found;
            res.success        = 1;
            res.last_insert_id = found.id;
            return res;
        }
    }

    strcpy(res.error_msg, "Невірний email або пароль");
    return res;
}

DbResult UserService::editProfile(int         user_id,
                                   const char* new_nick,
                                   const char* new_avatar) {
    DbResult res = {0, 0, -1, ""};

    User u;
    if (UserStorage::findById(user_id, u) == 0) {
        if (new_nick   && new_nick[0])   strncpy(u.nickname, new_nick,   49);
        if (new_avatar && new_avatar[0]) strncpy(u.avatar,   new_avatar, 254);

        if (UserStorage::update(user_id, u) == 0) {
            res.success = 1;
            return res;
        }
    }

    strcpy(res.error_msg, "Помилка оновлення профілю");
    return res;
}

bool UserService::isAdmin(const User& u) {
    return strcmp(u.role, "admin") == 0;
}