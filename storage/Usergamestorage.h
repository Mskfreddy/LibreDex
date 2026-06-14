#ifndef USER_GAME_STORAGE_H
#define USER_GAME_STORAGE_H

#include "../models/UserGame.h"

#define FILE_USER_GAMES "data/collection.bin"
#define MAX_USER_GAMES  10000

class UserGameStorage {
public:
    static int add          (UserGame& ug);
    static int readAll      (UserGame out[], int max);
    static int findByUser   (int user_id, UserGame out[], int max);
    static int findByUserAndGame(int user_id, int game_id, UserGame& out);
    static int updateStatus (int user_id, int game_id, int status);
    static int updateRating (int user_id, int game_id, int rating);
    static int removeEntry  (int user_id, int game_id);
    static int count        ();
private:
    static int writeAll     (const UserGame all[], int n);
};

#endif