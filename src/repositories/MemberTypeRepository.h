#pragma once

#include "database/Database.h"
#include "entities/MemberType.h"
#include <optional>
#include <vector>

class MemberTypeRepository {
private:
    Database& db_;

public:
    // 共用调用方的数据库连接, 方便多个操作使用同一个事务.
    explicit MemberTypeRepository(Database& db);

    void insert(const MemberType& type);
    // 查不到时返回 std::nullopt, SQL 执行失败时抛出异常.
    std::optional<MemberType> findById(int typeId);
    std::vector<MemberType> findAll();
    void update(const MemberType& type);
    void remove(int typeId);
};
