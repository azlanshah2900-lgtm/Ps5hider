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

static int table_callback(void *db_ptr, int argc, char **argv, char **col_name) {
    sqlite3 *db = (sqlite3 *)db_ptr;
    if (argc > 0 && argv[0]) {
        char sql[1024];
        snprintf(sql, sizeof(sql),
            "UPDATE %s SET visible = 0 WHERE titleId IN ("
            "'PPSA03420','PPSA04264','PPSA01721','PPSA04263',"
            "'CUSA00419','CUSA00411');",
            argv[0]);
        sqlite3_exec(db, sql, NULL, NULL, NULL);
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

    if (sqlite3_exec(db, find_tables, table_callback, db, &err_msg) != SQLITE_OK) {
        notify("Error updating app.db");
        sqlite3_free(err_msg);
        sqlite3_close(db);
        return 1;
    }

    sqlite3_close(db);
    notify("GTA 5 Hidden! Restart ShellUI or reboot to apply.");
    return 0;
}
