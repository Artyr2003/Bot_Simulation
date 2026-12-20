#pragma once

#include <sqlite3.h>
#include <string>
#include <stdexcept>
#include <vector>
#include <cstdint>
#include "Bot.h"
#include "GeneticsAnalyzer.h"

// Each click appends a complete snapshot; previous exports are retained.
class BotDatabase {
public:
    static int exportSnapshot(const std::string& fileName, const std::vector<Bot>& bots,
        sqlite3_int64* outExportId = nullptr) {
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
                if (outExportId) *outExportId = exportId;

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
                }
                catch (...) { sqlite3_finalize(stmt); throw; }
                sqlite3_finalize(stmt);
                exec(db, "COMMIT;");
                sqlite3_close(db);
                return count;
            }
            catch (...) { sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr); throw; }
        }
        catch (...) { sqlite3_close(db); throw; }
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


// --- Утилиты уровня файла: используются обоими классами БД (Этап 3) ---
namespace dbutil {
    inline void check(sqlite3* db, int rc) {
        if (rc != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
    inline void exec(sqlite3* db, const std::string& sql) {
        char* err = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
            const std::string message = err ? err : sqlite3_errmsg(db);
            sqlite3_free(err);
            throw std::runtime_error(message);
        }
    }
    inline std::string hashToHex(std::uint64_t h) {
        static const char* d = "0123456789abcdef";
        std::string s(16, '0');
        for (int i = 15; i >= 0; --i) { s[i] = d[h & 0xF]; h >>= 4; }
        return s;
    }
}

// --- Вторая БД: генетические группы (genetics.db) ---
class GeneticsDatabase {
public:
    // Выгрузка групп за ход. export_id синхронизируется с bots.db:
    // вызывать ПОСЛЕ BotDatabase::exportSnapshot в том же ходе.
    static sqlite3_int64 exportGroups(const std::string& geneticsFile,
        const std::string& botsFile,
        long long turn, int relativeThreshold,
        const std::vector<GeneticGroup>& groups,
        int totalBots) {
        sqlite3* db = nullptr;
        if (sqlite3_open(geneticsFile.c_str(), &db) != SQLITE_OK) {
            const std::string message = db ? sqlite3_errmsg(db) : "SQLite open failed";
            if (db) sqlite3_close(db);
            throw std::runtime_error(message);
        }
        try {
            dbutil::exec(db,
                "PRAGMA journal_mode=WAL;"
                "CREATE TABLE IF NOT EXISTS group_stats ("
                " export_id INTEGER NOT NULL,"
                " turn INTEGER NOT NULL,"
                " genome_key TEXT NOT NULL,"
                " population INTEGER NOT NULL,"
                " relative_threshold INTEGER NOT NULL);"
                "CREATE INDEX IF NOT EXISTS idx_group_stats_export ON group_stats(export_id);"
                "CREATE TABLE IF NOT EXISTS export_summary ("
                " export_id INTEGER PRIMARY KEY,"
                " turn INTEGER NOT NULL,"
                " group_count INTEGER NOT NULL,"
                " total_bots INTEGER NOT NULL,"
                " relative_threshold INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS export_counter ("
                " id INTEGER PRIMARY KEY CHECK(id=1), last_export_id INTEGER NOT NULL);"
                "INSERT OR IGNORE INTO export_counter(id,last_export_id) VALUES(1,0);");

            const sqlite3_int64 exportId = readBotsLastExportId(botsFile);

            dbutil::exec(db, "BEGIN IMMEDIATE;");
            try {
                // Счётчик genetics.db хранит тот же id, что и bots.db
                dbutil::exec(db, "UPDATE export_counter SET last_export_id=" +
                    std::to_string(exportId) + " WHERE id=1;");

                sqlite3_stmt* stmt = nullptr;
                dbutil::check(db, sqlite3_prepare_v2(db,
                    "INSERT INTO group_stats(export_id,turn,genome_key,population,relative_threshold)"
                    " VALUES(?,?,?,?,?);", -1, &stmt, nullptr));
                try {
                    for (const GeneticGroup& g : groups) {
                        sqlite3_bind_int64(stmt, 1, exportId);
                        sqlite3_bind_int64(stmt, 2, turn);
                        sqlite3_bind_text(stmt, 3, dbutil::hashToHex(g.hash).c_str(), -1, SQLITE_TRANSIENT);
                        sqlite3_bind_int(stmt, 4, g.population);
                        sqlite3_bind_int(stmt, 5, relativeThreshold);
                        const int rc = sqlite3_step(stmt);
                        if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
                        sqlite3_reset(stmt);
                        sqlite3_clear_bindings(stmt);
                    }
                }
                catch (...) { sqlite3_finalize(stmt); throw; }
                sqlite3_finalize(stmt);

                // Сводная запись: общее число групп на выгрузку
                sqlite3_stmt* sum = nullptr;
                dbutil::check(db, sqlite3_prepare_v2(db,
                    "INSERT INTO export_summary(export_id,turn,group_count,total_bots,relative_threshold)"
                    " VALUES(?,?,?,?,?);", -1, &sum, nullptr));
                sqlite3_bind_int64(sum, 1, exportId);
                sqlite3_bind_int64(sum, 2, turn);
                sqlite3_bind_int(sum, 3, (int)groups.size());
                sqlite3_bind_int(sum, 4, totalBots);
                sqlite3_bind_int(sum, 5, relativeThreshold);
                const int rcSum = sqlite3_step(sum);
                if (rcSum != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
                sqlite3_finalize(sum);

                dbutil::exec(db, "COMMIT;");
                sqlite3_close(db);
                return exportId;
            }
            catch (...) { sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr); throw; }
        }
        catch (...) { sqlite3_close(db); throw; }
    }

private:
    // Читает текущий last_export_id из bots.db (fallback: MAX(export_id), затем 0)
    static sqlite3_int64 readBotsLastExportId(const std::string& botsFile) {
        sqlite3* db = nullptr;
        if (sqlite3_open(botsFile.c_str(), &db) != SQLITE_OK) {
            if (db) sqlite3_close(db);
            return 0;
        }
        sqlite3_int64 id = 0;
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(db, "SELECT last_export_id FROM export_counter WHERE id=1;",
            -1, &st, nullptr) == SQLITE_OK) {
            if (sqlite3_step(st) == SQLITE_ROW)
                id = sqlite3_column_int64(st, 0);
            sqlite3_finalize(st);
        }
        if (id == 0) { // bots.db ещё пуст — берём MAX из снапшотов
            st = nullptr;
            if (sqlite3_prepare_v2(db, "SELECT MAX(export_id) FROM bot_snapshots;",
                -1, &st, nullptr) == SQLITE_OK) {
                if (sqlite3_step(st) == SQLITE_ROW)
                    id = sqlite3_column_int64(st, 0);
                sqlite3_finalize(st);
            }
        }
        sqlite3_close(db);
        return id;
    }
};
