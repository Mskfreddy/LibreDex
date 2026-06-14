#ifndef USER_GAME_H
#define USER_GAME_H

struct UserGame {
    int id;          // унікальний ID запису (додано для надійного оновлення)
    int user_id;
    int game_id;
    int status;      // 0=заплановано  1=в процесі  2=завершено
    int rating;      // 0-5
    char created_at[11]; // "YYYY-MM-DD\0"
};

#endif