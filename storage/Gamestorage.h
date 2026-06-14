#ifndef GAME_STORAGE_H
#define GAME_STORAGE_H

#include "../models/Game.h"

#define FILE_GAMES "data/games.bin"
#define MAX_GAMES  5000

class GameStorage {
public:
    static int add        (Game& g);
    static int readAll    (Game out[], int max);
    static int findById   (int id, Game& out);
    static int findByName (const char* query, Game* results, int maxResults);
    static int update     (int id, const Game& g);
    static int remove     (int id);
    static int count      ();
private:
    static int writeAll   (const Game all[], int n);
};

#endif