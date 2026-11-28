#pragma once
#include "database/DbConnection.hpp"
#include "model/User.hpp"
#include <expected>
#include <string>
#include <vector>

class UserRepository {
public:
    explicit UserRepository(DbConnection& db);
    [[nodiscard]] std::expected<std::uint64_t, std::string> create(const User& user) const;
    [[nodiscard]] std::expected<User, std::string> read(std::uint64_t id) const;
    [[nodiscard]] std::expected<std::vector<User>, std::string> list() const;
    [[nodiscard]] std::expected<void, std::string> update(const User& user) const;
    [[nodiscard]] std::expected<void, std::string> remove(std::uint64_t id) const;
private:
    DbConnection& connection;
    [[nodiscard]] std::string escape(const std::string& str) const;
};
