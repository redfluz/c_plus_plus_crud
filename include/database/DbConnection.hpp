#pragma once
#include <mysql.h>

class DbConnection {
public:
    DbConnection();
    ~DbConnection();
    DbConnection(const DbConnection&) = delete;
    DbConnection& operator=(const DbConnection&) = delete;
    [[nodiscard]] MYSQL* get() const;
private:
    MYSQL* conn_;
};
