#pragma once

#include "repositories/MemberRepository.h"
#include "repositories/MemberTypeRepository.h"
#include "repositories/CourseRepository.h"
#include "repositories/PurchaseRepository.h"

class PurchaseService {
    Database& db_;
    MemberRepository members_;
    MemberTypeRepository types_;
    CourseRepository courses_;
    PurchaseRepository purchases_;

public:
    explicit PurchaseService(Database& db);
    Purchase purchaseCourse(std::int64_t purchaseId, const std::string& memberId, const std::string& courseNumber, int units, const std::string& created);
    std::int64_t remainingUnits(const std::string& memberId, const std::string& courseNumber);
};
