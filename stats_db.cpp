#include <iostream>
#include <string>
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

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    string action = argv[1];

    // ── Статистика користувача ──
    if (action == "user_stats") {
        int uid = stoi(getArg(argc, argv, "user_id"));
        UserGame ugs[MAX_USER_GAMES];
        int n = UserGameStorage::findByUser(uid, ugs, MAX_USER_GAMES);

        int planned = 0, in_progress = 0, completed = 0;
        for (int i = 0; i < n; i++) {
            string st = ugs[i].status;
            if      (st == "planned")     planned++;
            else if (st == "in_progress") in_progress++;
            else if (st == "completed")   completed++;
        }

        printf("{\"total\":%d,\"planned\":%d,\"in_progress\":%d,\"completed\":%d}\n",
               n, planned, in_progress, completed);
    }

    // ── Статистика адміна ──
    else if (action == "admin_stats") {
        int total_users      = UserStorage::count();
        int total_games      = GameStorage::count();
        int total_user_games = UserGameStorage::count();

        printf("{\"total_cards\":%d,\"active_users\":%d,\"total_records\":%d}\n",
               total_games, total_users, total_user_games);
    }

    return 0;
}