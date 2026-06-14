#pragma once
#include <cstring>

#define MAX_USERS      1000
#define MAX_GAMES      5000
#define MAX_USER_GAMES 50000

#define OK  0
#define ERR 1

// ── Структура користувача ──
struct User {
    int  id;
    char nickname[50];
    char email[255];
    char password[255];   // bcrypt hash
    char avatar[255];
    char role[10];        // "user" | "admin"
};

// ── Структура гри (глобальна БД) ──
struct Game {
    int  id;
    char title[255];
    int  year;
    char genre[100];
    char developer[100];
    char publisher[100];
    char description[2000];
    char platforms[200];
    char features[1000];
    char cover[255];
};

// ── Зв'язок користувач–гра (персональна колекція) ──
struct UserGame {
    int  id;
    int  user_id;
    int  game_id;
    char status[20];   // "planned" | "in_progress" | "completed"
    int  rating;       // 0–5
};