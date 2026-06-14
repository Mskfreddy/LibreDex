#pragma once
#include "Struct.h"
#include <cstdio>
#include <cstring>
#include <stdlib.h>

// Всі масиви — статичні (global storage), щоб уникнути переповнення стеку

// ════════════════════════════════════════════════
//  UserStorage
// ════════════════════════════════════════════════
struct UserStorage {
    static const char* filename() { return "users.dat"; }

    static int readAll(User* buf, int maxN) {
        FILE* f = fopen(filename(), "rb");
        if (!f) return 0;
        int n = 0;
        while (n < maxN && fread(&buf[n], sizeof(User), 1, f) == 1) n++;
        fclose(f); return n;
    }
    static int writeAll(User* buf, int n) {
        FILE* f = fopen(filename(), "wb");
        if (!f) return ERR;
        fwrite(buf, sizeof(User), n, f);
        fclose(f); return OK;
    }
    static int nextId() {
        static User buf[MAX_USERS];
        int n = readAll(buf, MAX_USERS), mx = 0;
        for (int i=0;i<n;i++) if(buf[i].id>mx) mx=buf[i].id;
        return mx+1;
    }
    static int count() { static User buf[MAX_USERS]; return readAll(buf,MAX_USERS); }
    static int findById(int id, User& out) {
        static User buf[MAX_USERS];
        int n = readAll(buf,MAX_USERS);
        for(int i=0;i<n;i++) if(buf[i].id==id){out=buf[i];return OK;}
        return ERR;
    }
    static int findByEmail(const char* email, User& out) {
        static User buf[MAX_USERS];
        int n = readAll(buf,MAX_USERS);
        for(int i=0;i<n;i++) if(strcmp(buf[i].email,email)==0){out=buf[i];return OK;}
        return ERR;
    }
    static int add(User& u) {
        u.id = nextId();
        FILE* f = fopen(filename(),"ab");
        if(!f) return ERR;
        fwrite(&u,sizeof(User),1,f); fclose(f);
        return u.id;
    }
    static int update(int id, const User& upd) {
        static User buf[MAX_USERS];
        int n = readAll(buf,MAX_USERS);
        for(int i=0;i<n;i++) if(buf[i].id==id){buf[i]=upd;buf[i].id=id;break;}
        return writeAll(buf,n);
    }
};

// ════════════════════════════════════════════════
//  GameStorage
// ════════════════════════════════════════════════
struct GameStorage {
    static const char* filename() { return "games.dat"; }

    static int readAll(Game* buf, int maxN) {
        FILE* f = fopen(filename(),"rb");
        if(!f) return 0;
        int n=0;
        while(n<maxN && fread(&buf[n],sizeof(Game),1,f)==1) n++;
        fclose(f); return n;
    }
    static int writeAll(Game* buf, int n) {
        FILE* f = fopen(filename(),"wb");
        if(!f) return ERR;
        fwrite(buf,sizeof(Game),n,f); fclose(f); return OK;
    }
    static int count() {
        FILE* f = fopen(filename(),"rb");
        if(!f) return 0;
        fseek(f,0,SEEK_END);
        int n = (int)(ftell(f)/sizeof(Game));
        fclose(f); return n;
    }
    static int nextId() {
        // Read IDs only to find max
        FILE* f = fopen(filename(),"rb");
        if(!f) return 1;
        int mx=0; Game g;
        while(fread(&g,sizeof(Game),1,f)==1) if(g.id>mx) mx=g.id;
        fclose(f); return mx+1;
    }
    static int findById(int id, Game& out) {
        FILE* f = fopen(filename(),"rb");
        if(!f) return ERR;
        while(fread(&out,sizeof(Game),1,f)==1) {
            if(out.id==id){fclose(f);return OK;}
        }
        fclose(f); return ERR;
    }
    static int add(Game& g) {
        g.id = nextId();
        FILE* f = fopen(filename(),"ab");
        if(!f) return ERR;
        fwrite(&g,sizeof(Game),1,f); fclose(f);
        return g.id;
    }
    static int update(int id, const Game& upd) {
        // Read all, patch, write back using heap
        int n = count();
        Game* buf = (Game*)malloc(sizeof(Game)*(n+1));
        if(!buf) return ERR;
        FILE* f = fopen(filename(),"rb");
        int m=0;
        if(f){while(m<n && fread(&buf[m],sizeof(Game),1,f)==1) m++; fclose(f);}
        for(int i=0;i<m;i++) if(buf[i].id==id){buf[i]=upd;buf[i].id=id;break;}
        f=fopen(filename(),"wb");
        if(f){fwrite(buf,sizeof(Game),m,f);fclose(f);}
        free(buf); return OK;
    }
};

// ════════════════════════════════════════════════
//  UserGameStorage
// ════════════════════════════════════════════════
struct UserGameStorage {
    static const char* filename() { return "user_games.dat"; }

    static int readAll(UserGame* buf, int maxN) {
        FILE* f = fopen(filename(),"rb");
        if(!f) return 0;
        int n=0;
        while(n<maxN && fread(&buf[n],sizeof(UserGame),1,f)==1) n++;
        fclose(f); return n;
    }
    static int writeAll(UserGame* buf, int n) {
        FILE* f = fopen(filename(),"wb");
        if(!f) return ERR;
        fwrite(buf,sizeof(UserGame),n,f); fclose(f); return OK;
    }
    static int count() {
        FILE* f = fopen(filename(),"rb");
        if(!f) return 0;
        fseek(f,0,SEEK_END);
        int n = (int)(ftell(f)/sizeof(UserGame));
        fclose(f); return n;
    }
    static int nextId() {
        static UserGame buf[MAX_USER_GAMES];
        int n=readAll(buf,MAX_USER_GAMES),mx=0;
        for(int i=0;i<n;i++) if(buf[i].id>mx) mx=buf[i].id;
        return mx+1;
    }
    static int findById(int id, UserGame& out) {
        static UserGame buf[MAX_USER_GAMES];
        int n=readAll(buf,MAX_USER_GAMES);
        for(int i=0;i<n;i++) if(buf[i].id==id){out=buf[i];return OK;}
        return ERR;
    }
    static int add(UserGame& ug) {
        ug.id = nextId();
        FILE* f = fopen(filename(),"ab");
        if(!f) return ERR;
        fwrite(&ug,sizeof(UserGame),1,f); fclose(f);
        return ug.id;
    }
    static int findByUser(int uid, UserGame* out, int maxN) {
        static UserGame buf[MAX_USER_GAMES];
        int n=readAll(buf,MAX_USER_GAMES),m=0;
        for(int i=0;i<n&&m<maxN;i++) if(buf[i].user_id==uid) out[m++]=buf[i];
        return m;
    }
    static int updateStatus(int ug_id, int uid, const char* status) {
        static UserGame buf[MAX_USER_GAMES];
        int n=readAll(buf,MAX_USER_GAMES);
        for(int i=0;i<n;i++)
            if(buf[i].id==ug_id && buf[i].user_id==uid){strncpy(buf[i].status,status,19);break;}
        return writeAll(buf,n);
    }
    static int updateRating(int ug_id, int uid, int rating) {
        static UserGame buf[MAX_USER_GAMES];
        int n=readAll(buf,MAX_USER_GAMES);
        for(int i=0;i<n;i++)
            if(buf[i].id==ug_id && buf[i].user_id==uid){buf[i].rating=rating;break;}
        return writeAll(buf,n);
    }
    static int deleteByIdAndUser(int ug_id, int uid) {
        static UserGame in_buf[MAX_USER_GAMES];
        static UserGame out_buf[MAX_USER_GAMES];
        int n=readAll(in_buf,MAX_USER_GAMES),m=0;
        for(int i=0;i<n;i++)
            if(!(in_buf[i].id==ug_id && in_buf[i].user_id==uid)) out_buf[m++]=in_buf[i];
        return writeAll(out_buf,m);
    }
};