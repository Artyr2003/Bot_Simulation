#pragma once

#include <sqlite3.h>
#include <string>
#include <stdexcept>
#include <vector>
#include "Bot.h"

// Each click appends a complete snapshot; previous exports are retained.
class BotDatabase {
public:
    static int exportSnapshot(const std::string& fileName, const std::vector<Bot>& bots) {
        sqlite3* db = nullptr;
        if (sqlite3_open(fileName.c_str(), &db) != SQLITE_OK) {
            const std::string message = db ? sqlite3_errmsg(db) : "SQLite open failed";
            if (db) sqlite3_close(db);
            throw std::runtime_error(message);
        }
        try {
            exec(db,
                "PRAGMA journal_mode=WAL;"
                "CREATE TABLE IF NOT EXISTS bot_snapshots ("
                " export_id INTEGER NOT NULL, bot_id INTEGER NOT NULL,"
                " x INTEGER NOT NULL, y INTEGER NOT NULL,"
                " energy INTEGER NOT NULL, minerals INTEGER NOT NULL,"
                " direction INTEGER NOT NULL,"
                " exported_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);"
                "CREATE INDEX IF NOT EXISTS idx_bot_snapshots_export ON bot_snapshots(export_id);"
                "CREATE TABLE IF NOT EXISTS export_counter (id INTEGER PRIMARY KEY CHECK(id=1), last_export_id INTEGER NOT NULL);"
                "INSERT OR IGNORE INTO export_counter(id,last_export_id) VALUES(1,0);");
            exec(db, "BEGIN IMMEDIATE;");
            try {
                exec(db, "UPDATE export_counter SET last_export_id=last_export_id+1 WHERE id=1;");
                sqlite3_stmt* getId = nullptr;
                check(db, sqlite3_prepare_v2(db, "SELECT last_export_id FROM export_counter WHERE id=1;", -1, &getId, nullptr));
                if (sqlite3_step(getId) != SQLITE_ROW) { sqlite3_finalize(getId); throw std::runtime_error(sqlite3_errmsg(db)); }
                const sqlite3_int64 exportId = sqlite3_column_int64(getId, 0);
                sqlite3_finalize(getId);

                sqlite3_stmt* stmt = nullptr;
                check(db, sqlite3_prepare_v2(db,
                    "INSERT INTO bot_snapshots(export_id,bot_id,x,y,energy,minerals,direction) VALUES(?,?,?,?,?,?,?);",
                    -1, &stmt, nullptr));
                int count = 0;
                try {
                    for (const Bot& bot : bots) {
                        if (!bot.isAlive()) continue;
                        const Position& pos = bot.getPosition();
                        sqlite3_bind_int64(stmt, 1, exportId);
                        sqlite3_bind_int(stmt, 2, bot.id);
                        sqlite3_bind_int(stmt, 3, pos.x);
                        sqlite3_bind_int(stmt, 4, pos.y);
                        sqlite3_bind_int(stmt, 5, bot.getEnergy());
                        sqlite3_bind_int(stmt, 6, bot.getMinerals());
                        sqlite3_bind_int(stmt, 7, bot.getFacingDir());
                        const int rc = sqlite3_step(stmt);
                        if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
                        sqlite3_reset(stmt);
                        sqlite3_clear_bindings(stmt);
                        ++count;
                    }
                } catch (...) { sqlite3_finalize(stmt); throw; }
                sqlite3_finalize(stmt);
                exec(db, "COMMIT;");
                sqlite3_close(db);
                return count;
            } catch (...) { sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr); throw; }
        } catch (...) { sqlite3_close(db); throw; }
    }
private:
    static void check(sqlite3* db, int rc) {
        if (rc != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
    static void exec(sqlite3* db, const char* sql) {
        char* err = nullptr;
        const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &err);
        if (rc != SQLITE_OK) {
            const std::string message = err ? err : sqlite3_errmsg(db);
            sqlite3_free(err);
            throw std::runtime_error(message);
        }
    }
};
