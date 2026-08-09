#include <stdio.h>
#include "database.h"

sqlite3 *db;

int init_db(const char *db_path) {
    int rc = sqlite3_open(db_path, &db);
    if (rc) {
        fprintf(stderr, "Can't open database: %s\n", sqlite3_errmsg(db));
        return 0;
    }

    char *sql = "CREATE TABLE IF NOT EXISTS logs ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
                "user_id TEXT,"
                "event_type TEXT);";

    char *err_msg = 0;
    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        return 0;
    }
    return 1;
}

int log_event(const char *user_id, const char *event_type) {
    char sql[256];
    snprintf(sql, sizeof(sql), "INSERT INTO logs (user_id, event_type) VALUES ('%s', '%s');", 
             user_id, event_type);

    char *err_msg = 0;
    int rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Log Error: %s\n", err_msg);
        sqlite3_free(err_msg);
        return 0;
    }
    return 1;
}
