#include "repository/UserRepository.hpp"
#include <format>
#include <mysql.h>

UserRepository::UserRepository(DbConnection &db) : connection(db) {
}

std::string UserRepository::escape(const std::string &str) const {
    std::string out(str.length() * 2 + 1, '\0');
    const unsigned long new_len = mysql_real_escape_string(connection.get(), out.data(), str.c_str(), str.length());
    out.resize(new_len);
    return out;
}

std::expected<std::uint64_t, std::string> UserRepository::create(const User &user) const {
    const std::string name_esc = escape(user.name);
    const std::string query = std::format("INSERT INTO users (name, age) VALUES ('{}', {})", name_esc, user.age);
    if (mysql_query(connection.get(), query.c_str())) {
        return std::unexpected(mysql_error(connection.get()));
    }
    return mysql_insert_id(connection.get());
}

std::expected<User, std::string> UserRepository::read(std::uint64_t id) const {
    const std::string query = std::format("SELECT id, name, age FROM users WHERE id = {}", id);
    if (mysql_query(connection.get(), query.c_str())) {
        return std::unexpected(mysql_error(connection.get()));
    }

    MYSQL_RES *res = mysql_store_result(connection.get());
    if (!res) return std::unexpected("Failed to store result");

    const auto row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return std::unexpected("User not found");
    }

    User user{
        .id = std::stoull(row[0]),
        .name = row[1] ? row[1] : "",
        .age = std::stoi(row[2]),
    };
    mysql_free_result(res);
    return user;
}

std::expected<std::vector<User>, std::string> UserRepository::list() const {
    const std::string query = "SELECT id, name, age FROM users ORDER BY id";
    if (mysql_query(connection.get(), query.c_str())) {
        return std::unexpected(mysql_error(connection.get()));
    }

    MYSQL_RES *res = mysql_store_result(connection.get());
    if (!res) {
        return std::unexpected("Failed to store result");
    }

    std::vector<User> users;
    while (const auto row = mysql_fetch_row(res)) {
        users.push_back(User{
            .id = row[0] ? std::stoull(row[0]) : 0,
            .name = row[1] ? row[1] : "",
            .age = row[2] ? std::stoi(row[2]) : 0,
        });
    }
    mysql_free_result(res);
    return users;
}

std::expected<void, std::string> UserRepository::update(const User &user) const {
    const std::string name_esc = escape(user.name);
    const std::string query = std::format("UPDATE users SET name = '{}', age = {} WHERE id = {}", name_esc, user.age,
                                          user.id);
    if (mysql_query(connection.get(), query.c_str())) {
        return std::unexpected(mysql_error(connection.get()));
    }
    return {};
}

std::expected<void, std::string> UserRepository::remove(std::uint64_t id) const {
    const std::string query = std::format("DELETE FROM users WHERE id = {}", id);
    if (mysql_query(connection.get(), query.c_str())) {
        return std::unexpected(mysql_error(connection.get()));
    }
    return {};
}
