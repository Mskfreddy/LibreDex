#include <iostream>
#include <string>
#include <cstring>
#include "models/Struct.h"
#include "models/Storage.h"

using namespace std;

string getArg(int argc, char* argv[], const string& key) {
    string prefix = key + "=";
    for (int i = 2; i < argc; i++) {
        string arg = argv[i];
        if (arg.find(prefix) == 0) return arg.substr(prefix.length());
    }
    return "";
}

// Екранування рядка для JSON (лапки та зворотний слеш)
string jsonEscape(const char* s) {
    string out;
    for (int i = 0; s[i]; i++) {
        if (s[i] == '"')  { out += "\\\""; }
        else if (s[i] == '\\') { out += "\\\\"; }
        else out += s[i];
    }
    return out;
}

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    string action = argv[1];

    // ── Пошук за email ──
    if (action == "get_by_email") {
        string email = getArg(argc, argv, "email");
        User u;
        if (UserStorage::findByEmail(email.c_str(), u) == OK) {
            printf("{\"id\":%d,\"nickname\":\"%s\",\"email\":\"%s\","
                   "\"password_hash\":\"%s\",\"avatar\":\"%s\",\"role\":\"%s\"}\n",
                   u.id,
                   jsonEscape(u.nickname).c_str(),
                   jsonEscape(u.email).c_str(),
                   jsonEscape(u.password).c_str(),
                   jsonEscape(u.avatar).c_str(),
                   u.role);
        }
        // якщо не знайдено — нічого не виводимо (Python поверне None)
    }

    // ── Пошук за ID ──
    else if (action == "get_by_id") {
        int id = stoi(getArg(argc, argv, "id"));
        User u;
        if (UserStorage::findById(id, u) == OK) {
            printf("{\"id\":%d,\"nickname\":\"%s\",\"email\":\"%s\","
                   "\"avatar\":\"%s\",\"role\":\"%s\"}\n",
                   u.id,
                   jsonEscape(u.nickname).c_str(),
                   jsonEscape(u.email).c_str(),
                   jsonEscape(u.avatar).c_str(),
                   u.role);
        }
    }

    // ── Створення користувача ──
    else if (action == "create") {
        User u;
        memset(&u, 0, sizeof(User));
        strncpy(u.nickname, getArg(argc, argv, "nickname").c_str(), 49);
        strncpy(u.email,    getArg(argc, argv, "email").c_str(),    254);
        strncpy(u.password, getArg(argc, argv, "password").c_str(), 254);
        strncpy(u.role,     getArg(argc, argv, "role").c_str(),     9);
        strcpy(u.avatar, "images/avatars/default.png");

        int id = UserStorage::add(u);
        printf("{\"success\":1,\"id\":%d}\n", id);
    }

    // ── Оновлення профілю ──
    else if (action == "update") {
        int id = stoi(getArg(argc, argv, "id"));
        User u;
        if (UserStorage::findById(id, u) == OK) {
            string new_nick   = getArg(argc, argv, "nickname");
            string new_avatar = getArg(argc, argv, "avatar");
            if (!new_nick.empty())   strncpy(u.nickname, new_nick.c_str(),   49);
            if (!new_avatar.empty()) strncpy(u.avatar,   new_avatar.c_str(), 254);
            UserStorage::update(id, u);
            printf("{\"success\":1}\n");
        }
    }

    // ── Список усіх (адмін) ──
    else if (action == "get_all") {
        User users[MAX_USERS];
        int n = UserStorage::readAll(users, MAX_USERS);
        printf("[");
        for (int i = 0; i < n; i++) {
            if (i > 0) printf(",");
            printf("{\"id\":%d,\"nickname\":\"%s\",\"email\":\"%s\",\"role\":\"%s\"}",
                   users[i].id,
                   jsonEscape(users[i].nickname).c_str(),
                   jsonEscape(users[i].email).c_str(),
                   users[i].role);
        }
        printf("]\n");
    }

    return 0;
}