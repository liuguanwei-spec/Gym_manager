#include "Purchase.h"

Purchase::Purchase(std::int64_t purchaseId,
                    const std::string& memberId,
                    const std::string& courseId,
                    const std::string& createTime,
                    int units,
                    std::int64_t price,
                    int percent,
                    std::int64_t total)
                    :purchaseId_(purchaseId),
                    memberId_(memberId),
                    courseId_(courseId),
                    createTime_(createTime),
                    units_(units),
                    price_(price),
                    percent_(percent),
                    total_(total)
                    {}
std::int64_t Purchase::getPurchaseId() const {
    return purchaseId_;
}
const std::string& Purchase::getMemberId() const {
    return memberId_;

}
const std::string& Purchase::getCourseNum() const {
    return courseId_;
}
int Purchase::getUnits() const {
    return units_;
}
std::int64_t Purchase::getPrice() const {
    return price_;
}
int Purchase::getPercent() const {
    return percent_;
}
std::int64_t Purchase::getTotal() const {
    return total_;
}
const std::string& Purchase::getCreated() const {
    return createTime_;
}
