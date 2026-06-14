#ifndef STAT_SERVICE_H
#define STAT_SERVICE_H

#include "../models/UserStats.h"
#include "../models/AdminStats.h"

class StatService {
public:
    static UserStats  calculateUserStats (int user_id);
    static AdminStats calculateAdminStats();
};

#endif