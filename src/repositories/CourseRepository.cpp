#include "CourseRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Course readRow(const Database::Row& row) {
    return Course(row[0], row[1], row[2], std::stoll(row[3]));
}
} // namespace

CourseRepository::CourseRepository(Database& db) : db_(db) {}

void CourseRepository::insert(const Course& value) {
    db_.execute(
        "INSERT INTO course (course_number, course_name, coach_id, course_price) "
        "VALUES (" + db_.quote(value.getCourseNumber()) + ", " + db_.quote(value.getCourseName()) +
        ", " + db_.quote(value.getCoachId()) + ", " + std::to_string(value.getPrice()) + ")");
}

std::optional<Course> CourseRepository::findById(const std::string& courseNumber) {
    auto rows = db_.query(
        "SELECT course_number, course_name, coach_id, course_price FROM course "
        "WHERE course_number = " + db_.quote(courseNumber));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Course> CourseRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT course_number, course_name, coach_id, course_price FROM course
        ORDER BY course_number
    )");
    std::vector<Course> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void CourseRepository::update(const Course& value) {
    db_.execute(
        "UPDATE course SET course_name = " + db_.quote(value.getCourseName()) + ", coach_id = " +
        db_.quote(value.getCoachId()) + ", course_price = " + std::to_string(value.getPrice()) +
        " WHERE course_number = " + db_.quote(value.getCourseNumber()));
}

void CourseRepository::remove(const std::string& courseNumber) {
    db_.execute("DELETE FROM course WHERE course_number = " + db_.quote(courseNumber));
}

std::vector<Course> CourseRepository::findByCoachId(const std::string& coachId) {
    auto rows = db_.query(
        "SELECT course_number, course_name, coach_id, course_price FROM course "
        "WHERE coach_id = " + db_.quote(coachId) + " ORDER BY course_number");
    std::vector<Course> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}
