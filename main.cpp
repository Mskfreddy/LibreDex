#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

#include "storage/UserStorage.h"
#include "storage/GameStorage.h"
#include "storage/UserGameStorage.h"
#include "service/UserService.h"
#include "service/StatService.h"

// ── Глобальні буфери (не стек!) ──────────────────
static User     g_users[MAX_USERS];
static Game     g_games[MAX_GAMES];
static UserGame g_ug[MAX_USER_GAMES];

// Буфер для сортування пар (UG + Game)
struct Pair { UserGame ug; Game g; };
static Pair g_pairs[MAX_USER_GAMES];

// ── Helpers ───────────────────────────────────────
const char* getArg(int argc, char* argv[], const char* key) {
    int kl = strlen(key);
    for (int i = 3; i < argc; i++)
        if (strncmp(argv[i], key, kl) == 0 && argv[i][kl] == '=')
            return argv[i] + kl + 1;
    return "";
}

void js(const char* s) {
    for (int i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if      (c == '"')  printf("\\\"");
        else if (c == '\\') printf("\\\\");
        else if (c == '\n') printf("\\n");
        else if (c == '\r') printf("\\r");
        else if (c == '\t') printf("\\t");
        else if (c < 0x20)  printf("\\u%04x", (unsigned)c);
        else                putchar(c);
    }
}

const char* stLabel(int s) {
    if (s == 0) return "planned";
    if (s == 1) return "in_progress";
    return "completed";
}

int stFromStr(const char* s) {
    if (strcmp(s, "in_progress") == 0) return 1;
    if (strcmp(s, "completed")   == 0) return 2;
    return 0;
}

char lc(char c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c;
}

bool strContainsCI(const char* a, const char* b) {
    if (!b || !b[0]) return true;
    int la = strlen(a), lb = strlen(b);
    for (int i = 0; i <= la - lb; i++) {
        bool match = true;
        for (int j = 0; j < lb; j++) {
            if (lc(a[i+j]) != lc(b[j])) { match = false; break; }
        }
        if (match) return true;
    }
    return false;
}

// ── Print helpers ─────────────────────────────────
void printUser(const User& u, bool withPw) {
    printf("{\"id\":%d,\"nickname\":\"", u.id); js(u.nickname);
    printf("\",\"email\":\"");          js(u.email);
    printf("\",\"avatar\":\"");         js(u.avatar);
    printf("\",\"role\":\"%s\"",        u.role);
    if (withPw) { printf(",\"password_hash\":\""); js(u.password); printf("\""); }
    printf("}");
}

void printGame(const Game& g) {
    printf("{\"id\":%d,\"title\":\"", g.id); js(g.title);
    printf("\",\"year\":%d,\"genre\":\"", g.year); js(g.genre);
    printf("\",\"developer\":\"");   js(g.developer);
    printf("\",\"publisher\":\"");   js(g.publisher);
    printf("\",\"platforms\":\"");   js(g.platforms);
    printf("\",\"description\":\""); js(g.description);
    printf("\",\"cover_image\":\""); js(g.cover_image);
    printf("\"}");
}

void printUG(const UserGame& ug, const Game& g) {
    printf("{\"id\":%d,\"user_id\":%d,\"game_id\":%d,",
           ug.id, ug.user_id, ug.game_id);
    printf("\"status\":\"%s\",\"status_int\":%d,\"rating\":%d,",
           stLabel(ug.status), ug.status, ug.rating);
    printf("\"title\":\"");          js(g.title);
    printf("\",\"year\":%d,\"genre\":\"", g.year); js(g.genre);
    printf("\",\"cover_image\":\""); js(g.cover_image);
    printf("\",\"developer\":\"");   js(g.developer);
    printf("\"}");
}

// ── Компаратори для qsort ─────────────────────────
int cmpByName(const void* a, const void* b) {
    return strcmp(((Pair*)a)->g.title, ((Pair*)b)->g.title);
}
int cmpByYear(const void* a, const void* b) {
    return ((Pair*)b)->g.year - ((Pair*)a)->g.year;
}
int cmpByRating(const void* a, const void* b) {
    return ((Pair*)b)->ug.rating - ((Pair*)a)->ug.rating;
}

// ═══════════════════════════════════════════════════
//  МОДУЛЬ: user
// ═══════════════════════════════════════════════════
void handleUser(int argc, char* argv[]) {
    const char* ac = argv[2];

    if (strcmp(ac, "get_by_email") == 0) {
        User u;
        if (UserStorage::findByEmail(getArg(argc, argv, "email"), u) == 0)
            printUser(u, true);
    }
    else if (strcmp(ac, "get_by_id") == 0) {
        User u;
        if (UserStorage::findById(atoi(getArg(argc, argv, "id")), u) == 0)
            printUser(u, false);
    }
    else if (strcmp(ac, "create") == 0) {
        const char* nick = getArg(argc, argv, "nickname");
        const char* em   = getArg(argc, argv, "email");
        const char* pw   = getArg(argc, argv, "password");
        const char* role = getArg(argc, argv, "role");

        User ex;
        if (UserStorage::findByEmail(em, ex) == 0) {
            printf("{\"success\":0,\"error\":\"Email вже існує\"}");
            return;
        }
        User u;
        memset(&u, 0, sizeof(User));
        strncpy(u.nickname, nick, 49);
        strncpy(u.email,    em,   254);
        strncpy(u.password, pw,   254);
        strncpy(u.role, (role && role[0]) ? role : "user", 9);

        int id = UserStorage::add(u);
        if (id > 0) printf("{\"success\":1,\"id\":%d}", id);
        else        printf("{\"success\":0,\"error\":\"Помилка запису\"}");
    }
    else if (strcmp(ac, "update") == 0) {
        int id = atoi(getArg(argc, argv, "id"));
        User u;
        if (UserStorage::findById(id, u) == 0) {
            const char* n = getArg(argc, argv, "nickname");
            const char* a = getArg(argc, argv, "avatar");
            if (n && n[0]) strncpy(u.nickname, n, 49);
            if (a && a[0]) strncpy(u.avatar,   a, 254);
            UserStorage::update(id, u);
            printf("{\"success\":1}");
        } else {
            printf("{\"success\":0,\"error\":\"Не знайдено\"}");
        }
    }
    else if (strcmp(ac, "get_all") == 0) {
        int n = UserStorage::readAll(g_users, MAX_USERS);
        printf("[");
        for (int i = 0; i < n; i++) {
            if (i) printf(",");
            printUser(g_users[i], false);
        }
        printf("]");
    }
}

// ═══════════════════════════════════════════════════
//  МОДУЛЬ: game
// ═══════════════════════════════════════════════════
void handleGame(int argc, char* argv[]) {
    const char* ac = argv[2];

    // game add_global
    if (strcmp(ac, "add_global") == 0) {
        Game g;
        memset(&g, 0, sizeof(Game));
        strncpy(g.title,       getArg(argc, argv, "title"),       254);
        g.year = atoi(getArg(argc, argv, "year"));
        strncpy(g.genre,       getArg(argc, argv, "genre"),        99);
        strncpy(g.developer,   getArg(argc, argv, "developer"),   254);
        strncpy(g.publisher,   getArg(argc, argv, "publisher"),   254);
        strncpy(g.platforms,   getArg(argc, argv, "platforms"),   254);
        strncpy(g.description, getArg(argc, argv, "description"), 999);
        strncpy(g.cover_image, getArg(argc, argv, "cover_image"), 254);

        int id = GameStorage::add(g);
        if (id > 0) printf("{\"success\":1,\"game_id\":%d}", id);
        else        printf("{\"success\":0,\"error\":\"Помилка запису\"}");
    }

    // game update_global
    else if (strcmp(ac, "update_global") == 0) {
        int gid = atoi(getArg(argc, argv, "game_id"));
        Game g;
        if (GameStorage::findById(gid, g) != 0) {
            printf("{\"success\":0,\"error\":\"Гру не знайдено\"}");
            return;
        }

        const char* title       = getArg(argc, argv, "title");
        const char* year_s      = getArg(argc, argv, "year");
        const char* genre       = getArg(argc, argv, "genre");
        const char* developer   = getArg(argc, argv, "developer");
        const char* publisher   = getArg(argc, argv, "publisher");
        const char* platforms   = getArg(argc, argv, "platforms");
        const char* description = getArg(argc, argv, "description");
        const char* cover_image = getArg(argc, argv, "cover_image");

        if (title       && title[0])       strncpy(g.title,       title,       254);
        if (year_s      && year_s[0])      g.year = atoi(year_s);
        if (genre       && genre[0])       strncpy(g.genre,       genre,        99);
        strncpy(g.developer,   developer,   254);
        strncpy(g.publisher,   publisher,   254);
        strncpy(g.platforms,   platforms,   254);
        if (description && description[0]) strncpy(g.description, description, 999);
        if (cover_image && cover_image[0]) strncpy(g.cover_image, cover_image, 254);

        GameStorage::update(gid, g);
        printf("{\"success\":1}");
    }

    // game delete_global — видаляє гру І всі записи колекцій де вона є
    else if (strcmp(ac, "delete_global") == 0) {
        int gid = atoi(getArg(argc, argv, "game_id"));
        Game g;
        if (GameStorage::findById(gid, g) != 0) {
            printf("{\"success\":0,\"error\":\"Гру не знайдено\"}");
            return;
        }

        // Спочатку видаляємо всі записи колекцій з цією грою
        int n = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].game_id == gid) {
                UserGameStorage::removeEntry(g_ug[i].user_id, gid);
            }
        }

        // Потім видаляємо саму гру
        GameStorage::remove(gid);
        printf("{\"success\":1}");
    }

    // game get_global_all
    else if (strcmp(ac, "get_global_all") == 0) {
        int n = GameStorage::readAll(g_games, MAX_GAMES);
        printf("[");
        for (int i = 0; i < n; i++) {
            if (i) printf(",");
            printGame(g_games[i]);
        }
        printf("]");
    }

    // game check_title
    else if (strcmp(ac, "check_title") == 0) {
        const char* title = getArg(argc, argv, "title");
        int n = GameStorage::readAll(g_games, MAX_GAMES);
        for (int i = 0; i < n; i++) {
            if (strcmp(g_games[i].title, title) == 0) {
                printf("{\"exists\":1}");
                return;
            }
        }
        printf("{\"exists\":0}");
    }

    // game add_to_collection
    else if (strcmp(ac, "add_to_collection") == 0) {
        UserGame ug;
        memset(&ug, 0, sizeof(UserGame));
        ug.user_id = atoi(getArg(argc, argv, "user_id"));
        ug.game_id = atoi(getArg(argc, argv, "game_id"));
        ug.status  = stFromStr(getArg(argc, argv, "status"));
        ug.rating  = atoi(getArg(argc, argv, "rating"));

        int id = UserGameStorage::add(ug);
        printf("{\"success\":1,\"collection_id\":%d}", id);
    }

    // game get_by_gameid
    else if (strcmp(ac, "get_by_gameid") == 0) {
        int gid = atoi(getArg(argc, argv, "game_id"));
        int uid = atoi(getArg(argc, argv, "user_id"));
        int n   = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].game_id == gid && g_ug[i].user_id == uid) {
                Game g;
                if (GameStorage::findById(gid, g) == 0) printUG(g_ug[i], g);
                return;
            }
        }
    }

    // game get_all
    else if (strcmp(ac, "get_all") == 0) {
        int         uid = atoi(getArg(argc, argv, "user_id"));
        const char* sf  = getArg(argc, argv, "status");
        const char* qr  = getArg(argc, argv, "query");
        const char* sr  = getArg(argc, argv, "sort");

        int n = UserGameStorage::findByUser(uid, g_ug, MAX_USER_GAMES);

        int m = 0;
        for (int i = 0; i < n; i++) {
            if (sf && sf[0] && strcmp(sf, "all") != 0)
                if (strcmp(stLabel(g_ug[i].status), sf) != 0) continue;

            Game g;
            if (GameStorage::findById(g_ug[i].game_id, g) != 0) continue;

            if (qr && qr[0] && !strContainsCI(g.title, qr)) continue;

            g_pairs[m].ug = g_ug[i];
            g_pairs[m].g  = g;
            m++;
        }

        if (strcmp(sr, "year") == 0)
            qsort(g_pairs, m, sizeof(Pair), cmpByYear);
        else if (strcmp(sr, "rating") == 0)
            qsort(g_pairs, m, sizeof(Pair), cmpByRating);
        else
            qsort(g_pairs, m, sizeof(Pair), cmpByName);

        printf("[");
        for (int i = 0; i < m; i++) {
            if (i) printf(",");
            printUG(g_pairs[i].ug, g_pairs[i].g);
        }
        printf("]");
    }

    // game get_one
    else if (strcmp(ac, "get_one") == 0) {
        int ugid = atoi(getArg(argc, argv, "id"));
        int uid  = atoi(getArg(argc, argv, "user_id"));
        int n    = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].id == ugid && g_ug[i].user_id == uid) {
                Game g;
                if (GameStorage::findById(g_ug[i].game_id, g) == 0)
                    printUG(g_ug[i], g);
                return;
            }
        }
    }

    // game get_detail
    else if (strcmp(ac, "get_detail") == 0) {
        Game g;
        if (GameStorage::findById(atoi(getArg(argc, argv, "game_id")), g) == 0)
            printGame(g);
    }

    // game update_status
    else if (strcmp(ac, "update_status") == 0) {
        int uid  = atoi(getArg(argc, argv, "user_id"));
        int ugid = atoi(getArg(argc, argv, "id"));
        int st   = stFromStr(getArg(argc, argv, "status"));
        int n    = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].id == ugid && g_ug[i].user_id == uid) {
                UserGameStorage::updateStatus(uid, g_ug[i].game_id, st);
                printf("{\"success\":1}");
                return;
            }
        }
        printf("{\"success\":0,\"error\":\"Не знайдено\"}");
    }

    // game update_rating
    else if (strcmp(ac, "update_rating") == 0) {
        int uid  = atoi(getArg(argc, argv, "user_id"));
        int ugid = atoi(getArg(argc, argv, "id"));
        int rat  = atoi(getArg(argc, argv, "rating"));
        int n    = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].id == ugid && g_ug[i].user_id == uid) {
                UserGameStorage::updateRating(uid, g_ug[i].game_id, rat);
                printf("{\"success\":1}");
                return;
            }
        }
        printf("{\"success\":0,\"error\":\"Не знайдено\"}");
    }

    // game delete
    else if (strcmp(ac, "delete") == 0) {
        int ugid = atoi(getArg(argc, argv, "id"));
        int uid  = atoi(getArg(argc, argv, "user_id"));
        int n    = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        for (int i = 0; i < n; i++) {
            if (g_ug[i].id == ugid && g_ug[i].user_id == uid) {
                UserGameStorage::removeEntry(uid, g_ug[i].game_id);
                printf("{\"success\":1}");
                return;
            }
        }
        printf("{\"success\":0,\"error\":\"Не знайдено\"}");
    }

    // game get_recent
    else if (strcmp(ac, "get_recent") == 0) {
        int lim = atoi(getArg(argc, argv, "limit"));
        if (lim <= 0) lim = 10;
        int n  = GameStorage::readAll(g_games, MAX_GAMES);
        int st = n - lim;
        if (st < 0) st = 0;
        printf("[");
        for (int i = n - 1; i >= st; i--) {
            if (i < n - 1) printf(",");
            printf("{\"id\":%d,\"title\":\"", g_games[i].id);
            js(g_games[i].title);
            printf("\",\"year\":%d,\"genre\":\"", g_games[i].year);
            js(g_games[i].genre);
            printf("\",\"cover_image\":\"");
            js(g_games[i].cover_image);
            printf("\"}");
        }
        printf("]");
    }

    // game get_all_admin
    else if (strcmp(ac, "get_all_admin") == 0) {
        const char* sf = getArg(argc, argv, "status");
        int n = UserGameStorage::readAll(g_ug, MAX_USER_GAMES);
        printf("[");
        bool first = true;
        for (int i = 0; i < n; i++) {
            if (sf && sf[0] && strcmp(sf, "all") != 0)
                if (strcmp(stLabel(g_ug[i].status), sf) != 0) continue;
            Game g;
            if (GameStorage::findById(g_ug[i].game_id, g) != 0) continue;
            if (!first) printf(",");
            printUG(g_ug[i], g);
            first = false;
        }
        printf("]");
    }
}

// ═══════════════════════════════════════════════════
//  МОДУЛЬ: stats
// ═══════════════════════════════════════════════════
void handleStats(int argc, char* argv[]) {
    const char* ac = argv[2];

    if (strcmp(ac, "user_stats") == 0) {
        UserStats s = StatService::calculateUserStats(
            atoi(getArg(argc, argv, "user_id")));
        printf("{\"total\":%d,\"planned\":%d,\"in_progress\":%d,\"completed\":%d}",
               s.total, s.planned, s.in_progress, s.completed);
    }
    else if (strcmp(ac, "admin_stats") == 0) {
        AdminStats s  = StatService::calculateAdminStats();
        int total_rec = UserGameStorage::count();
        printf("{\"total_cards\":%d,\"active_users\":%d,"
               "\"completed\":%d,\"in_progress\":%d,\"total_records\":%d}",
               s.total_cards, s.active_users,
               s.completed, s.in_progress, total_rec);
    }
}

// ═══════════════════════════════════════════════════
//  ТОЧКА ВХОДУ
// ═══════════════════════════════════════════════════
int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("{\"error\":\"Usage: libredex_core <module> <action> [k=v...]\"}");
        return 1;
    }
    const char* mod = argv[1];
    if      (strcmp(mod, "user")  == 0) handleUser (argc, argv);
    else if (strcmp(mod, "game")  == 0) handleGame (argc, argv);
    else if (strcmp(mod, "stats") == 0) handleStats(argc, argv);
    else printf("{\"error\":\"Unknown module: %s\"}", mod);
    printf("\n");
    return 0;
}