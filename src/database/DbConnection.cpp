#include "database/DbConnection.hpp"
#include <stdexcept>
#include <cstdlib>
#include <string>

DbConnection::DbConnection() {
    conn_ = mysql_init(nullptr);
    if (!conn_) throw std::runtime_error("mysql_init failed");

    const char *host = std::getenv("DB_HOST") ? std::getenv("DB_HOST") : "127.0.0.1";
    const char *user = std::getenv("DB_USER") ? std::getenv("DB_USER") : "root";
    const char *pass = std::getenv("DB_PASS") ? std::getenv("DB_PASS") : "";
    const char *db = std::getenv("DB_NAME") ? std::getenv("DB_NAME") : "testdb";

    unsigned int port = 3306;
    if (const char *p = std::getenv("DB_PORT")) port = std::stoi(p);

    if (!mysql_real_connect(conn_, host, user, pass, db, port, nullptr, 0)) {
        const std::string err = mysql_error(conn_);
        mysql_close(conn_);
        throw std::runtime_error("DB Connection failed: " + err);
    }
}

DbConnection::~DbConnection() {
    if (conn_) mysql_close(conn_);
}

MYSQL *DbConnection::get() const { return conn_; }
