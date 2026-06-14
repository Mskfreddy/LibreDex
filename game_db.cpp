#include <iostream>
#include <string>
#include <cstring>
#include <algorithm>
#include <vector>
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

string jsonEscape(const char* s) {
    string out;
    for (int i = 0; s[i]; i++) {
        if      (s[i] == '"')  out += "\\\"";
        else if (s[i] == '\\') out += "\\\\";
        else if (s[i] == '\n') out += "\\n";
        else out += s[i];
    }
    return out;
}

string toLower(const string& s) {
    string r = s;
    for (char& c : r) c = tolower((unsigned char)c);
    return r;
}

void printUserGame(const UserGame& ug, const Game& g) {
    printf("{\"id\":%d,\"game_id\":%d,\"title\":\"%s\","
           "\"year\":%d,\"genre\":\"%s\",\"status\":\"%s\","
           "\"rating\":%d,\"cover\":\"%s\",\"description\":\"%s\"}",
           ug.id, g.id,
           jsonEscape(g.title).c_str(),
           g.year,
           jsonEscape(g.genre).c_str(),
           ug.status,
           ug.rating,
           jsonEscape(g.cover).c_str(),
           jsonEscape(g.description).c_str());
}

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    string action = argv[1];

    // ── Додати гру + запис у колекцію ──
    if (action == "add") {
        Game g;
        memset(&g, 0, sizeof(Game));
        strncpy(g.title, getArg(argc, argv, "title").c_str(), 254);
        string yr = getArg(argc, argv, "year");
        g.year = yr.empty() ? 0 : stoi(yr);
        strncpy(g.genre, getArg(argc, argv, "genre").c_str(), 99);

        int game_id = GameStorage::add(g);

        UserGame ug;
        memset(&ug, 0, sizeof(UserGame));
        ug.user_id = stoi(getArg(argc, argv, "user_id"));
        ug.game_id = game_id;
        strncpy(ug.status, getArg(argc, argv, "status").c_str(), 19);
        string rat = getArg(argc, argv, "rating");
        ug.rating = rat.empty() ? 0 : stoi(rat);

        UserGameStorage::add(ug);
        printf("{\"success\":1,\"game_id\":%d}\n", game_id);
    }

    // ── Колекція користувача ──
    else if (action == "get_all") {
        int uid = stoi(getArg(argc, argv, "user_id"));
        string status_filter = getArg(argc, argv, "status");
        string query         = toLower(getArg(argc, argv, "query"));
        string sort_by       = getArg(argc, argv, "sort");

        UserGame ugs[MAX_USER_GAMES];
        int n = UserGameStorage::findByUser(uid, ugs, MAX_USER_GAMES);

        // Збираємо відповідні записи
        vector<pair<UserGame, Game>> results;
        for (int i = 0; i < n; i++) {
            if (status_filter != "all" && !status_filter.empty()
                && string(ugs[i].status) != status_filter) continue;

            Game g;
            if (GameStorage::findById(ugs[i].game_id, g) != OK) continue;

            if (!query.empty() && toLower(g.title).find(query) == string::npos) continue;

            results.push_back({ugs[i], g});
        }

        // Сортування
        if (sort_by == "year") {
            sort(results.begin(), results.end(),
                 [](auto& a, auto& b){ return a.second.year > b.second.year; });
        } else if (sort_by == "rating") {
            sort(results.begin(), results.end(),
                 [](auto& a, auto& b){ return a.first.rating > b.first.rating; });
        } else { // name
            sort(results.begin(), results.end(),
                 [](auto& a, auto& b){ return string(a.second.title) < string(b.second.title); });
        }

        printf("[");
        for (size_t i = 0; i < results.size(); i++) {
            if (i > 0) printf(",");
            printUserGame(results[i].first, results[i].second);
        }
        printf("]\n");
    }

    // ── Один запис (для редагування) ──
    else if (action == "get_one") {
        int ug_id  = stoi(getArg(argc, argv, "id"));
        int uid    = stoi(getArg(argc, argv, "user_id"));
        UserGame ug;
        if (UserGameStorage::findById(ug_id, ug) == OK && ug.user_id == uid) {
            Game g;
            if (GameStorage::findById(ug.game_id, g) == OK) {
                printUserGame(ug, g);
                printf("\n");
            }
        }
    }

    // ── Деталі гри (для сторінки деталей) ──
    else if (action == "get_detail") {
        int gid = stoi(getArg(argc, argv, "id"));
        Game g;
        if (GameStorage::findById(gid, g) == OK) {
            printf("{\"id\":%d,\"title\":\"%s\",\"year\":%d,\"genre\":\"%s\","
                   "\"developer\":\"%s\",\"publisher\":\"%s\","
                   "\"description\":\"%s\",\"platforms\":\"%s\","
                   "\"features\":\"%s\",\"cover\":\"%s\","
                   "\"status\":\"\",\"rating\":0}\n",
                   g.id,
                   jsonEscape(g.title).c_str(),
                   g.year,
                   jsonEscape(g.genre).c_str(),
                   jsonEscape(g.developer).c_str(),
                   jsonEscape(g.publisher).c_str(),
                   jsonEscape(g.description).c_str(),
                   jsonEscape(g.platforms).c_str(),
                   jsonEscape(g.features).c_str(),
                   jsonEscape(g.cover).c_str());
        }
    }

    // ── Оновити статус ──
    else if (action == "update_status") {
        int ug_id  = stoi(getArg(argc, argv, "id"));
        int uid    = stoi(getArg(argc, argv, "user_id"));
        string st  = getArg(argc, argv, "status");
        UserGameStorage::updateStatus(ug_id, uid, st.c_str());
        printf("{\"success\":1}\n");
    }

    // ── Оновити рейтинг ──
    else if (action == "update_rating") {
        int ug_id  = stoi(getArg(argc, argv, "id"));
        int uid    = stoi(getArg(argc, argv, "user_id"));
        int rating = stoi(getArg(argc, argv, "rating"));
        UserGameStorage::updateRating(ug_id, uid, rating);
        printf("{\"success\":1}\n");
    }

    // ── Оновити дані гри ──
    else if (action == "update") {
        int gid = stoi(getArg(argc, argv, "id"));
        Game g;
        if (GameStorage::findById(gid, g) == OK) {
            string title  = getArg(argc, argv, "title");
            string yr     = getArg(argc, argv, "year");
            string genre  = getArg(argc, argv, "genre");
            string status = getArg(argc, argv, "status");
            if (!title.empty())  strncpy(g.title, title.c_str(), 254);
            if (!yr.empty())     g.year = stoi(yr);
            if (!genre.empty())  strncpy(g.genre, genre.c_str(), 99);
            GameStorage::update(gid, g);

            // Також оновити статус у user_games якщо передано user_id
            string uid_s = getArg(argc, argv, "user_id");
            if (!uid_s.empty() && !status.empty()) {
                // знайдемо запис UG
                UserGame ugs[MAX_USER_GAMES];
                int n = UserGameStorage::readAll(ugs, MAX_USER_GAMES);
                int uid = stoi(uid_s);
                for (int i = 0; i < n; i++) {
                    if (ugs[i].game_id == gid && ugs[i].user_id == uid) {
                        UserGameStorage::updateStatus(ugs[i].id, uid, status.c_str());
                        break;
                    }
                }
            }
            printf("{\"success\":1}\n");
        }
    }

    // ── Видалити гру з колекції ──
    else if (action == "delete") {
        int ug_id = stoi(getArg(argc, argv, "id"));
        int uid   = stoi(getArg(argc, argv, "user_id"));
        UserGameStorage::deleteByIdAndUser(ug_id, uid);
        printf("{\"success\":1}\n");
    }

    // ── Всі ігри (адмін) ──
    else if (action == "get_all_admin") {
        string sf = getArg(argc, argv, "status");
        UserGame ugs[MAX_USER_GAMES];
        int n = UserGameStorage::readAll(ugs, MAX_USER_GAMES);
        printf("[");
        bool first = true;
        for (int i = 0; i < n; i++) {
            if (sf != "all" && !sf.empty() && string(ugs[i].status) != sf) continue;
            Game g;
            if (GameStorage::findById(ugs[i].game_id, g) != OK) continue;
            if (!first) printf(",");
            printUserGame(ugs[i], g);
            first = false;
        }
        printf("]\n");
    }

    // ── Останні додані картки ──
    else if (action == "get_recent") {
        string lim_s = getArg(argc, argv, "limit");
        int lim = lim_s.empty() ? 10 : stoi(lim_s);
        Game games[MAX_GAMES];
        int n = GameStorage::readAll(games, MAX_GAMES);
        printf("[");
        int start = max(0, n - lim);
        for (int i = n - 1; i >= start; i--) {
            if (i < n - 1) printf(",");
            printf("{\"id\":%d,\"title\":\"%s\",\"year\":%d,\"genre\":\"%s\"}",
                   games[i].id,
                   jsonEscape(games[i].title).c_str(),
                   games[i].year,
                   jsonEscape(games[i].genre).c_str());
        }
        printf("]\n");
    }

    return 0;
}