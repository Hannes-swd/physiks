#include "Database.h"
#include <sqlite3.h>
#include <sstream>
#include <iostream>
#include <ctime>

using db3 = sqlite3;

bool Database::open(const std::string& path) {
    db3* db = nullptr;
    int rc = sqlite3_open(path.c_str(), &db);
    if (rc != SQLITE_OK) {
        lastError_ = sqlite3_errmsg(db);
        sqlite3_close(db);
        return false;
    }
    db_ = db;
    sqlite3_exec((db3*)db_, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    return createSchema();
}

void Database::close() {
    if (db_) { sqlite3_close((db3*)db_); db_ = nullptr; }
}

bool Database::execSQL(const std::string& sql) {
    char* err = nullptr;
    int rc = sqlite3_exec((db3*)db_, sql.c_str(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        lastError_ = err ? err : "Unknown error";
        sqlite3_free(err);
        return false;
    }
    return true;
}

bool Database::createSchema() {
    const char* schema = R"(
    CREATE TABLE IF NOT EXISTS scenes (
        id          INTEGER PRIMARY KEY AUTOINCREMENT,
        name        TEXT NOT NULL,
        created_at  TEXT,
        gravity     REAL DEFAULT 9.81,
        wind_x      REAL DEFAULT 0,
        wind_y      REAL DEFAULT 0,
        wind_z      REAL DEFAULT 0,
        time_scale  REAL DEFAULT 1
    );
    CREATE TABLE IF NOT EXISTS scene_objects (
        id          INTEGER PRIMARY KEY AUTOINCREMENT,
        scene_id    INTEGER,
        name        TEXT,
        shape       INTEGER,
        pos_x REAL, pos_y REAL, pos_z REAL,
        scale_x REAL, scale_y REAL, scale_z REAL,
        mass        REAL DEFAULT 1,
        friction    REAL DEFAULT 0.5,
        restitution REAL DEFAULT 0.35,
        drag        REAL DEFAULT 0.3,
        is_static   INTEGER DEFAULT 0,
        color_r REAL, color_g REAL, color_b REAL,
        mesh_path   TEXT,
        FOREIGN KEY(scene_id) REFERENCES scenes(id) ON DELETE CASCADE
    );
    CREATE TABLE IF NOT EXISTS object_templates (
        id          INTEGER PRIMARY KEY AUTOINCREMENT,
        name        TEXT,
        shape       INTEGER,
        scale_x REAL, scale_y REAL, scale_z REAL,
        mass        REAL, friction REAL, restitution REAL, drag REAL,
        color_r REAL, color_g REAL, color_b REAL
    );
    )";
    return execSQL(schema);
}

bool Database::saveScene(const std::string& name,
                          const std::vector<SceneObject>& objects,
                          const PhysicsSettings& settings)
{
    if (!db_) return false;

    // Timestamp
    time_t t = time(nullptr);
    char buf[64]; strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));

    std::ostringstream ss;
    ss << "INSERT INTO scenes(name,created_at,gravity,wind_x,wind_y,wind_z,time_scale) VALUES('"
       << name << "','" << buf << "',"
       << settings.gravity << ","
       << settings.wind.x << "," << settings.wind.y << "," << settings.wind.z << ","
       << settings.timeScale << ");";
    if (!execSQL(ss.str())) return false;

    db3* db = (db3*)db_;
    long long sceneId = sqlite3_last_insert_rowid(db);

    for (const auto& o : objects) {
        std::ostringstream os;
        os << "INSERT INTO scene_objects VALUES(NULL,"
           << sceneId << ",'"
           << o.name << "'," << (int)o.shape << ","
           << o.position.x << "," << o.position.y << "," << o.position.z << ","
           << o.scale.x    << "," << o.scale.y    << "," << o.scale.z    << ","
           << o.mass << "," << o.friction << "," << o.restitution << "," << o.dragCoefficient << ","
           << (int)o.isStatic << ","
           << o.material.color.r << "," << o.material.color.g << "," << o.material.color.b << ",'"
           << o.meshPath << "');";
        execSQL(os.str());
    }
    return true;
}

bool Database::loadScene(int sceneId,
                          std::vector<SceneObject>& objects,
                          PhysicsSettings& settings)
{
    if (!db_) return false;
    db3* db = (db3*)db_;

    // Load settings
    {
        std::string q = "SELECT gravity,wind_x,wind_y,wind_z,time_scale FROM scenes WHERE id=" + std::to_string(sceneId) + ";";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, q.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            settings.gravity       = (float)sqlite3_column_double(stmt, 0);
            settings.wind.x        = (float)sqlite3_column_double(stmt, 1);
            settings.wind.y        = (float)sqlite3_column_double(stmt, 2);
            settings.wind.z        = (float)sqlite3_column_double(stmt, 3);
            settings.timeScale     = (float)sqlite3_column_double(stmt, 4);
        }
        sqlite3_finalize(stmt);
    }

    // Load objects
    objects.clear();
    {
        std::string q = "SELECT name,shape,pos_x,pos_y,pos_z,scale_x,scale_y,scale_z,mass,friction,restitution,drag,is_static,color_r,color_g,color_b,mesh_path FROM scene_objects WHERE scene_id=" + std::to_string(sceneId) + ";";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, q.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return false;

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            SceneObject o;
            o.id        = sceneId * 1000 + (int)objects.size() + 1;
            o.name      = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            o.shape     = (ShapeType)sqlite3_column_int(stmt,  1);
            o.position  = {(float)sqlite3_column_double(stmt,2),(float)sqlite3_column_double(stmt,3),(float)sqlite3_column_double(stmt,4)};
            o.scale     = {(float)sqlite3_column_double(stmt,5),(float)sqlite3_column_double(stmt,6),(float)sqlite3_column_double(stmt,7)};
            o.mass      = (float)sqlite3_column_double(stmt, 8);
            o.friction  = (float)sqlite3_column_double(stmt, 9);
            o.restitution=(float)sqlite3_column_double(stmt,10);
            o.dragCoefficient=(float)sqlite3_column_double(stmt,11);
            o.isStatic  = sqlite3_column_int(stmt,12) != 0;
            o.material.color = {(float)sqlite3_column_double(stmt,13),(float)sqlite3_column_double(stmt,14),(float)sqlite3_column_double(stmt,15)};
            const char* mp = reinterpret_cast<const char*>(sqlite3_column_text(stmt,16));
            if (mp) o.meshPath = mp;
            o.updateInertia();
            objects.push_back(o);
        }
        sqlite3_finalize(stmt);
    }
    return true;
}

std::vector<SavedScene> Database::listScenes() {
    std::vector<SavedScene> list;
    if (!db_) return list;

    db3* db = (db3*)db_;
    const char* q = "SELECT id,name,created_at FROM scenes ORDER BY id DESC;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, q, -1, &stmt, nullptr) != SQLITE_OK) return list;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        SavedScene s;
        s.id        = sqlite3_column_int(stmt,0);
        const char* n  = reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
        const char* dt = reinterpret_cast<const char*>(sqlite3_column_text(stmt,2));
        s.name      = n  ? n  : "";
        s.createdAt = dt ? dt : "";
        list.push_back(s);
    }
    sqlite3_finalize(stmt);
    return list;
}

bool Database::deleteScene(int sceneId) {
    return execSQL("DELETE FROM scenes WHERE id=" + std::to_string(sceneId) + ";");
}

bool Database::saveTemplate(const std::string& name, const SceneObject& obj) {
    std::ostringstream ss;
    ss << "INSERT INTO object_templates(name,shape,scale_x,scale_y,scale_z,mass,friction,restitution,drag,color_r,color_g,color_b) VALUES('"
       << name << "'," << (int)obj.shape << ","
       << obj.scale.x << "," << obj.scale.y << "," << obj.scale.z << ","
       << obj.mass << "," << obj.friction << "," << obj.restitution << "," << obj.dragCoefficient << ","
       << obj.material.color.r << "," << obj.material.color.g << "," << obj.material.color.b << ");";
    return execSQL(ss.str());
}

std::vector<SceneObject> Database::listTemplates() {
    std::vector<SceneObject> list;
    if (!db_) return list;

    db3* db = (db3*)db_;
    const char* q = "SELECT id,name,shape,scale_x,scale_y,scale_z,mass,friction,restitution,drag,color_r,color_g,color_b FROM object_templates;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, q, -1, &stmt, nullptr) != SQLITE_OK) return list;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        SceneObject o;
        o.id       = sqlite3_column_int(stmt,0);
        const char* n = reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
        o.name     = n ? n : "";
        o.shape    = (ShapeType)sqlite3_column_int(stmt,2);
        o.scale    = {(float)sqlite3_column_double(stmt,3),(float)sqlite3_column_double(stmt,4),(float)sqlite3_column_double(stmt,5)};
        o.mass     = (float)sqlite3_column_double(stmt,6);
        o.friction = (float)sqlite3_column_double(stmt,7);
        o.restitution=(float)sqlite3_column_double(stmt,8);
        o.dragCoefficient=(float)sqlite3_column_double(stmt,9);
        o.material.color = {(float)sqlite3_column_double(stmt,10),(float)sqlite3_column_double(stmt,11),(float)sqlite3_column_double(stmt,12)};
        o.updateInertia();
        list.push_back(o);
    }
    sqlite3_finalize(stmt);
    return list;
}

bool Database::deleteTemplate(int tplId) {
    return execSQL("DELETE FROM object_templates WHERE id=" + std::to_string(tplId) + ";");
}
