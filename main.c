#include <stdio.h>
#include <string.h>
#include "sqlite3.h"

typedef struct {
    int type;
    int reqId;
    int priority;
    int msgId;
    int targetId;
    int userId;
    int unk1;
    int unk2;
    int appId;
    int errorNum;
    int unk3;
    unsigned char useIconImageUri;
    char message[1024];
    char iconUri[1024];
    char unk[1024];
} OrbisNotificationRequest;

int sceKernelSendNotificationRequest(int device, OrbisNotificationRequest *req, size_t size, int blocking);

static void notify(const char *msg) {
    OrbisNotificationRequest req;
    memset(&req, 0, sizeof(req));
    req.type = 0;
    req.targetId = -1;
    req.useIconImageUri = 1;
    strncpy(req.message, msg, sizeof(req.message) - 1);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static int hid_count = 0;
static int unhid_count = 0;

static int toggle_callback(void *db_ptr, int argc, char **argv, char **col_name) {
    sqlite3 *db = (sqlite3 *)db_ptr;
    if (argc > 0 && argv[0]) {
        const char *table = argv[0];
        char query[512];
        sqlite3_stmt *stmt;

        snprintf(query, sizeof(query),
            "SELECT visible FROM %s WHERE titleId IN ("
            "'PPSA03420','PPSA04264','PPSA01721','PPSA04263',"
            "'CUSA00419','CUSA00411') LIMIT 1;",
            table);

        if (sqlite3_prepare_v2(db, query, -1, &stmt, NULL) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                int current_vis = sqlite3_column_int(stmt, 0);
                int new_vis = (current_vis == 0) ? 1 : 0;

                char update_sql[1024];
                snprintf(update_sql, sizeof(update_sql),
                    "UPDATE %s SET visible = %d WHERE titleId IN ("
                    "'PPSA03420','PPSA04264','PPSA01721','PPSA04263',"
                    "'CUSA00419','CUSA00411');",
                    table, new_vis);

                sqlite3_exec(db, update_sql, NULL, NULL, NULL);

                if (new_vis == 0) {
                    hid_count++;
                } else {
                    unhid_count++;
                }
            }
            sqlite3_finalize(stmt);
        }
    }
    return 0;
}

int main() {
    sqlite3 *db = NULL;
    const char *db_path = "/system_data/priv/mms/app.db";

    if (sqlite3_open(db_path, &db) != SQLITE_OK) {
        notify("Error: Could not open app.db");
        return 1;
    }

    const char *find_tables = "SELECT name FROM sqlite_master WHERE type='table' AND name LIKE 'tbl_appbrowse_%';";
    char *err_msg = NULL;

    if (sqlite3_exec(db, find_tables, toggle_callback, db, &err_msg) != SQLITE_OK) {
        notify("Error updating app.db");
        sqlite3_free(err_msg);
        sqlite3_close(db);
        return 1;
    }

    sqlite3_close(db);

    if (hid_count > 0) {
        notify("GTA 5 Hidden! Restart ShellUI or reboot to apply.");
    } else if (unhid_count > 0) {
        notify("GTA 5 Unhidden! Restart ShellUI or reboot to apply.");
    } else {
        notify("GTA 5 Title ID not found in app.db.");
    }

    return 0;
}
