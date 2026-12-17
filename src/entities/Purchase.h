#pragma once

#include <cstdint>
#include <string>

class Purchase{
private:
    std::int64_t purchaseId_;
    std::string memberId_;
    std::string courseId_;
    std::string createTime_;
    int units_;
    std::int64_t price_;
    int percent_;
    std::int64_t total_;
public:
    Purchase(std::int64_t purchaseId,
            const std::string& memberId,
            const std::string& courseId,
            const std::string& createTime,
            int units,
            std::int64_t price,
            int percent,
            std::int64_t total);
    std::int64_t getPurchaseId() const;
    const std::string& getMemberId() const;
    const std::string& getCourseNum() const;
    int getUnits() const;
    std::int64_t getPrice() const;
    int getPercent() const;
    std::int64_t getTotal() const;
    const std::string& getCreated() const;
};
