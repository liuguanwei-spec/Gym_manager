#pragma once

#include "database/Database.h"
#include "entities/Member.h"
#include <cstdint>
#include <optional>
#include <vector>

class MemberRepository {
    Database& db_;

public:
    explicit MemberRepository(Database& db);
    void insert(const Member& value);
    std::optional<Member> findById(const std::string& memberId);
    std::vector<Member> findAll();
    void update(const Member& value);
    void remove(const std::string& memberId);
    std::optional<Member> findByPhone(const std::string& phone);

    // 正数充值, 负数扣款. 会员不存在或余额不足时返回 false.
    bool adjustBalance(const std::string& memberId, std::int64_t delta);
};
