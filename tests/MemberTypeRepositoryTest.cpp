#include "database/Schema.h"
#include "repositories/MemberTypeRepository.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

int main() {
    // 每次测试使用全新的内存数据库, 不影响 gym.db.
    Database db(":memory:");
    Schema::initialize(db);
    MemberTypeRepository repo(db);
    assert(repo.findAll().empty());
    assert(!repo.findById(1));

    const MemberType vip(2, "VIP's 会员", 90);
    repo.insert(vip);
    repo.insert(MemberType(1, "普通会员", 100));
    const auto types = repo.findAll();
    assert(types.size() == 2 && types[0].getTypeId() == 1);
    assert(types[1].getTypeName() == vip.getTypeName());

    auto type = repo.findById(2);
    assert(type && type->getPercent() == 90);
    type->setTypeName("金卡");
    type->setPercent(80);
    repo.update(*type);
    const auto updated = repo.findById(2);
    assert(updated && updated->getTypeName() == "金卡" && updated->getPercent() == 80);
    assert(repo.findById(1).value().getPercent() == 100);

    try {
        repo.insert(MemberType(3, "金卡", 75));
        assert(false && "Duplicate name accepted");
    } catch (const std::runtime_error&) {
        assert(sqlite3_extended_errcode(db.getConnection()) == SQLITE_CONSTRAINT_UNIQUE);
    }

    db.beginTransaction();
    repo.remove(2);
    assert(!repo.findById(2));
    db.rollback();
    assert(repo.findById(2));
    repo.remove(2);
    assert(!repo.findById(2) && repo.findAll().size() == 1);
    assert(sqlite3_next_stmt(db.getConnection(), nullptr) == nullptr);
    std::cout << "MemberTypeRepository 测试通过\n";
}
