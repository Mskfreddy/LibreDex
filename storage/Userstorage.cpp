#include "UserStorage.h"
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

static void ensureDataDir() {
    MKDIR("data");
}

int UserStorage::add(User& u) {
    ensureDataDir();
    u.id = count() + 1;

    FILE* f = fopen(FILE_USERS, "ab");
    if (!f) return -1;
    fwrite(&u, sizeof(User), 1, f);
    fclose(f);
    return u.id;
}

int UserStorage::readAll(User out[], int max) {
    FILE* f = fopen(FILE_USERS, "rb");
    if (!f) return 0;
    int n = 0;
    while (n < max && fread(&out[n], sizeof(User), 1, f) == 1)
        n++;
    fclose(f);
    return n;
}

int UserStorage::findById(int id, User& out) {
    User all[MAX_USERS];
    int  n = readAll(all, MAX_USERS);
    for (int i = 0; i < n; i++)
        if (all[i].id == id) { out = all[i]; return 0; }
    return -1;
}

int UserStorage::findByEmail(const char* email, User& out) {
    User all[MAX_USERS];
    int  n = readAll(all, MAX_USERS);
    for (int i = 0; i < n; i++)
        if (strcmp(all[i].email, email) == 0) { out = all[i]; return 0; }
    return -1;
}

int UserStorage::update(int id, const User& u) {
    User all[MAX_USERS];
    int  n = readAll(all, MAX_USERS);
    for (int i = 0; i < n; i++) {
        if (all[i].id == id) {
            all[i]    = u;
            all[i].id = id;
            return writeAll(all, n);
        }
    }
    return -1;
}

int UserStorage::count() {
    FILE* f = fopen(FILE_USERS, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    int n = (int)(ftell(f) / sizeof(User));
    fclose(f);
    return n;
}

int UserStorage::writeAll(const User all[], int n) {
    ensureDataDir();
    FILE* f = fopen(FILE_USERS, "wb");
    if (!f) return -1;
    fwrite(all, sizeof(User), n, f);
    fclose(f);
    return 0;
}