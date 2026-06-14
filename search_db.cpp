#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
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

string toLower(const string& s) {
    string r = s;
    for (char& c : r) c = tolower((unsigned char)c);
    return r;
}

string jsonEscape(const char* s) {
    string out;
    for (int i = 0; s[i]; i++) {
        if      (s[i] == '"')  out += "\\\"";
        else if (s[i] == '\\') out += "\\\\";
        else out += s[i];
    }
    return out;
}

// Відстань Левенштейна (для нечіткого пошуку)
int levenshtein(const string& a, const string& b) {
    int m = a.size(), n = b.size();
    vector<vector<int>> dp(m+1, vector<int>(n+1));
    for (int i = 0; i <= m; i++) dp[i][0] = i;
    for (int j = 0; j <= n; j++) dp[0][j] = j;
    for (int i = 1; i <= m; i++)
        for (int j = 1; j <= n; j++)
            dp[i][j] = (a[i-1] == b[j-1])
                ? dp[i-1][j-1]
                : 1 + min({dp[i-1][j], dp[i][j-1], dp[i-1][j-1]});
    return dp[m][n];
}

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    string action = argv[1];

    // ── Повнотекстовий пошук по глобальній БД ігор ──
    if (action == "search") {
        string query = toLower(getArg(argc, argv, "query"));
        string lim_s = getArg(argc, argv, "limit");
        int lim = lim_s.empty() ? 20 : stoi(lim_s);

        Game games[MAX_GAMES];
        int n = GameStorage::readAll(games, MAX_GAMES);

        // Збираємо результати з оцінкою релевантності
        vector<pair<int, int>> scored; // (score, index)
        for (int i = 0; i < n; i++) {
            string title = toLower(games[i].title);
            string genre = toLower(games[i].genre);

            int score = 0;
            if (title == query)                      score = 100; // точний збіг
            else if (title.find(query) != string::npos) score = 80; // підрядок
            else if (genre.find(query) != string::npos) score = 60; // збіг у жанрі
            else {
                // Нечіткий пошук (Левенштейн для коротких запитів)
                if (query.size() >= 3) {
                    int dist = levenshtein(title.substr(0, min(title.size(), query.size()+2)), query);
                    if (dist <= 2) score = max(0, 40 - dist * 10);
                }
            }
            if (score > 0) scored.push_back({score, i});
        }

        sort(scored.begin(), scored.end(),
             [](auto& a, auto& b){ return a.first > b.first; });

        printf("[");
        int shown = 0;
        for (auto& [sc, idx] : scored) {
            if (shown >= lim) break;
            if (shown > 0) printf(",");
            printf("{\"id\":%d,\"title\":\"%s\",\"year\":%d,\"genre\":\"%s\",\"score\":%d}",
                   games[idx].id,
                   jsonEscape(games[idx].title).c_str(),
                   games[idx].year,
                   jsonEscape(games[idx].genre).c_str(),
                   sc);
            shown++;
        }
        printf("]\n");
    }

    // ── Сортування масиву ігор ──
    else if (action == "sort") {
        string by = getArg(argc, argv, "by");
        // Використовується через game_db при get_all
        printf("{\"info\":\"sorting handled in game_db\"}\n");
    }

    return 0;
}