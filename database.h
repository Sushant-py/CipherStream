#ifndef DATABASE_H
#define DATABASE_H

#include <sqlite3.h>

int init_db(const char *db_path);
int log_event(const char *user_id, const char *event_type);

#endif
