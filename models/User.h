#ifndef USER_H
#define USER_H

struct User {
    int  id;
    char nickname[50];
    char email[255];
    char password[255];
    char avatar[255];
    char role[10];   // "user" або "admin"
};

#endif