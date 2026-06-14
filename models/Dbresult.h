#ifndef DB_RESULT_H
#define DB_RESULT_H

struct DbResult {
    int  success;
    int  rows_affected;
    int  last_insert_id;
    char error_msg[255];
};

#endif