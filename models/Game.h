#ifndef GAME_H
#define GAME_H

struct Game {
    int  id;
    char title[255];
    int  year;
    char genre[100];
    char developer[255];
    char publisher[255];
    char platforms[255];
    char description[1000];
    char features[1000];
    char cover_image[255];
    char sys_req_min[500];
    char sys_req_rec[500];
    char created_at[11];
};

#endif