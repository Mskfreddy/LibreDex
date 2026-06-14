#include "UserGameStorage.h"
#include <cstdio>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

static void ensureDataDir() { MKDIR("data"); }
static UserGame _ug_buf[MAX_USER_GAMES];
static UserGame _ug_out[MAX_USER_GAMES];

int UserGameStorage::add(UserGame& ug) {
    ensureDataDir();
    ug.id = count() + 1;
    FILE* f = fopen(FILE_USER_GAMES, "ab");
    if (!f) return -1;
    fwrite(&ug, sizeof(UserGame), 1, f);
    fclose(f);
    return ug.id;
}

int UserGameStorage::readAll(UserGame out[], int max) {
    FILE* f = fopen(FILE_USER_GAMES, "rb");
    if (!f) return 0;
    int n = 0;
    while (n < max && fread(&out[n], sizeof(UserGame), 1, f) == 1)
        n++;
    fclose(f);
    return n;
}

int UserGameStorage::findByUser(int user_id, UserGame out[], int max) {
    int n     = readAll(_ug_buf, MAX_USER_GAMES);
    int found = 0;
    for (int i = 0; i < n && found < max; i++)
        if (_ug_buf[i].user_id == user_id)
            out[found++] = _ug_buf[i];
    return found;
}

int UserGameStorage::findByUserAndGame(int user_id, int game_id, UserGame& out) {
    int n = readAll(_ug_buf, MAX_USER_GAMES);
    for (int i = 0; i < n; i++)
        if (_ug_buf[i].user_id == user_id && _ug_buf[i].game_id == game_id) {
            out = _ug_buf[i]; return 0;
        }
    return -1;
}

int UserGameStorage::updateStatus(int user_id, int game_id, int status) {
    int n = readAll(_ug_buf, MAX_USER_GAMES);
    for (int i = 0; i < n; i++)
        if (_ug_buf[i].user_id == user_id && _ug_buf[i].game_id == game_id) {
            _ug_buf[i].status = status;
            return writeAll(_ug_buf, n);
        }
    return -1;
}

int UserGameStorage::updateRating(int user_id, int game_id, int rating) {
    int n = readAll(_ug_buf, MAX_USER_GAMES);
    for (int i = 0; i < n; i++)
        if (_ug_buf[i].user_id == user_id && _ug_buf[i].game_id == game_id) {
            _ug_buf[i].rating = rating;
            return writeAll(_ug_buf, n);
        }
    return -1;
}

int UserGameStorage::removeEntry(int user_id, int game_id) {
    int n = readAll(_ug_buf, MAX_USER_GAMES);
    int m = 0;
    bool found = false;
    for (int i = 0; i < n; i++) {
        if (_ug_buf[i].user_id == user_id && _ug_buf[i].game_id == game_id) {
            found = true; continue;
        }
        _ug_out[m++] = _ug_buf[i];
    }
    if (!found) return -1;
    return writeAll(_ug_out, m);
}

int UserGameStorage::count() {
    FILE* f = fopen(FILE_USER_GAMES, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    int n = (int)(ftell(f) / sizeof(UserGame));
    fclose(f);
    return n;
}

int UserGameStorage::writeAll(const UserGame all[], int n) {
    ensureDataDir();
    FILE* f = fopen(FILE_USER_GAMES, "wb");
    if (!f) return -1;
    fwrite(all, sizeof(UserGame), n, f);
    fclose(f);
    return 0;
}