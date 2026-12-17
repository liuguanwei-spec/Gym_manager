#include "repositories/RechargeRepository.h"
#include "MemberService.h"
#include "ServiceSupport.h"

using namespace service;

// 初始化会员和会员类型仓库.
MemberService::MemberService(Database& db)
    : db_(db), members_(db), types_(db) {}

// 检查会员必填信息, 手机号归属和会员类型.
void MemberService::validate(const Member& member) {
    checkText(member.getMemberId(), "会员编号不能为空");
    checkText(member.getId(), "身份编号不能为空");
    checkText(member.getName(), "姓名不能为空");
    checkText(member.getPhoneNumber(), "手机号不能为空");
    auto owner = members_.findByPhone(member.getPhoneNumber());
    require(!owner || owner->getMemberId() == member.getMemberId(), "手机号已被注册");
    require(types_.findById(member.getTypeId()).has_value(), "会员类型不存在");
}

// 注册会员, 如有初始充值则一并入账.
void MemberService::registerMember(const Member& member, std::optional<Recharge> initial) {
    Transaction tx(db_);
    validate(member);
    require(!members_.findById(member.getMemberId()), "会员编号已存在");
    require(member.getBalance() == 0, "新会员初始余额必须为0");
    members_.insert(member);
    // 首次充值和注册共用事务, 任何一步失败都回滚.
    if (initial) {
        checkTime(initial->getCreateTime());
        require(initial->getMemberId() == member.getMemberId() && initial->getAmount() > 0,
                "初始充值信息无效");
        require(members_.adjustBalance(member.getMemberId(), initial->getAmount()), "初始充值失败");
        RechargeRepository(db_).insert(*initial);
    }
    tx.commit();
}

// 更新会员资料并防止直接修改账户余额.
void MemberService::updateMember(const Member& member) {
    Transaction tx(db_);
    validate(member);
    auto old = getMember(member.getMemberId());
    require(old.getBalance() == member.getBalance(), "修改资料时不能变更余额, 请刷新后重试");
    members_.update(member);
    tx.commit();
}

// 确认余额为零后删除会员.
void MemberService::deleteMember(const std::string& memberId) {
    Transaction tx(db_);
    require(getMember(memberId).getBalance() == 0, "会员仍有余额");
    members_.remove(memberId);
    tx.commit();
}

// 按会员编号查询会员资料.
Member MemberService::getMember(const std::string& memberId) {
    return required(members_.findById(memberId), "会员不存在");
}

// 查询所有会员.
std::vector<Member> MemberService::getAllMembers() {
    return members_.findAll();
}

// 新增会员类型及其实付比例.
void MemberService::addMemberType(const MemberType& type) {
    checkText(type.getTypeName(), "会员类型名称不能为空");
    types_.insert(type);
}

// 修改会员类型名称和实付比例.
void MemberService::updateMemberType(const MemberType& type) {
    Transaction tx(db_);
    checkText(type.getTypeName(), "会员类型名称不能为空");
    getMemberType(type.getTypeId());
    types_.update(type);
    tx.commit();
}

// 按类型编号删除会员类型.
void MemberService::deleteMemberType(int typeId) {
    Transaction tx(db_);
    getMemberType(typeId);
    types_.remove(typeId);
    tx.commit();
}

// 按类型编号查询会员类型.
MemberType MemberService::getMemberType(int typeId) {
    return required(types_.findById(typeId), "会员类型不存在");
}

// 查询所有会员类型.
std::vector<MemberType> MemberService::getAllMemberTypes() {
    return types_.findAll();
}
