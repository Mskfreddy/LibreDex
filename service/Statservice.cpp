#include "StatService.h"
#include "storage/UserGameStorage.h"
#include "storage/UserStorage.h"

UserStats StatService::calculateUserStats(int user_id) {
    UserStats s = {user_id, 0, 0, 0, 0};

    UserGame all[MAX_USER_GAMES];
    int n = UserGameStorage::readAll(all, MAX_USER_GAMES);

    for (int i = 0; i < n; i++) {
        // ВИПРАВЛЕННЯ: Пропускаємо чужі записи ТА видалені (де game_id або user_id дорівнює 0)
        if (all[i].user_id != user_id || all[i].user_id == 0 || all[i].game_id == 0) continue;
        
        s.total++;
        if (all[i].status == 0) s.planned++;
        if (all[i].status == 1) s.in_progress++;
        if (all[i].status == 2) s.completed++;
    }
    return s;
}

AdminStats StatService::calculateAdminStats() {
    AdminStats s = {0, 0, 0, 0};

    UserGame all[MAX_USER_GAMES];
    int n = UserGameStorage::readAll(all, MAX_USER_GAMES);
    
    // Унікальні user_id через простий масив
    int ids[MAX_USERS];
    int id_count = 0;

    for (int i = 0; i < n; i++) {
        // ВИПРАВЛЕННЯ: Ігноруємо видалені записи (сміття у файлі)
        if (all[i].user_id == 0 || all[i].game_id == 0) continue;

        s.total_cards++; // Рахуємо тільки реальні існуючі записи

        if (all[i].status == 2) s.completed++;
        if (all[i].status == 1) s.in_progress++;

        bool found = false;
        for (int j = 0; j < id_count; j++)
            if (ids[j] == all[i].user_id) { found = true; break; }
        if (!found && id_count < MAX_USERS)
            ids[id_count++] = all[i].user_id;
    }

    s.active_users = id_count;
    return s;
}