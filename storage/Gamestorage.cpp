#include "GameStorage.h"
#include <cstdio>
#include <cstring>
#include <stdlib.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

static void ensureDataDir() { MKDIR("data"); }
static Game _g_buf[MAX_GAMES];
static Game _g_out[MAX_GAMES];

int GameStorage::add(Game& g) {
    ensureDataDir();
    g.id = count() + 1;
    FILE* f = fopen(FILE_GAMES, "ab");
    if (!f) return -1;
    fwrite(&g, sizeof(Game), 1, f);
    fclose(f);
    return g.id;
}

int GameStorage::readAll(Game out[], int max) {
    FILE* f = fopen(FILE_GAMES, "rb");
    if (!f) return 0;
    int n = 0;
    while (n < max && fread(&out[n], sizeof(Game), 1, f) == 1)
        n++;
    fclose(f);
    return n;
}

int GameStorage::findById(int id, Game& out) {
    FILE* f = fopen(FILE_GAMES, "rb");
    if (!f) return -1;
    Game temp;
    while (fread(&temp, sizeof(Game), 1, f) == 1) {
        if (temp.id == id) { out = temp; fclose(f); return 0; }
    }
    fclose(f);
    return -1;
}

int GameStorage::findByName(const char* query, Game* results, int maxResults) {
    FILE* f = fopen(FILE_GAMES, "rb");
    if (!f) return 0;
    Game temp;
    int found = 0;
    while (fread(&temp, sizeof(Game), 1, f) == 1 && found < maxResults)
        if (strstr(temp.title, query)) results[found++] = temp;
    fclose(f);
    return found;
}

int GameStorage::update(int id, const Game& g) {
    int n = readAll(_g_buf, MAX_GAMES);
    for (int i = 0; i < n; i++) {
        if (_g_buf[i].id == id) {
            _g_buf[i] = g;
            _g_buf[i].id = id;
            return writeAll(_g_buf, n);
        }
    }
    return -1;
}

int GameStorage::remove(int id) {
    int n = readAll(_g_buf, MAX_GAMES);
    int m = 0;
    bool found = false;
    for (int i = 0; i < n; i++) {
        if (_g_buf[i].id == id) { found = true; continue; }
        _g_out[m++] = _g_buf[i];
    }
    if (!found) return -1;
    return writeAll(_g_out, m);
}

int GameStorage::count() {
    FILE* f = fopen(FILE_GAMES, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    int n = (int)(ftell(f) / sizeof(Game));
    fclose(f);
    return n;
}

int GameStorage::writeAll(const Game all[], int n) {
    ensureDataDir();
    FILE* f = fopen(FILE_GAMES, "wb");
    if (!f) return -1;
    fwrite(all, sizeof(Game), n, f);
    fclose(f);
    return 0;
}