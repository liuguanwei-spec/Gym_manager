#include "ConsoleUI.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <limits>
#include "../../sqlite3.h"

void ConsoleUI::showMainMenu() {
    loadData(); // 加载数据
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n========== 健身房管理系统 ========== " << std::endl;
        std::cout << "1. 会员管理" << std::endl;
        std::cout << "2. 课程管理" << std::endl;
        std::cout << "3. 教练管理" << std::endl;
        std::cout << "0. 退出系统" << std::endl;
        std::cout << "请选择: ";
        std::cin >> choice;

        switch (choice) {
            case 1: showMemberMenu(); break;
            case 2: showCourseMenu(); break;
            case 3: showCoachMenu(); break;
            case 0: 
                saveData(); // 保存数据
                std::cout << "感谢使用，系统退出！" << std::endl; 
                break;
            default: std::cout << "无效选择，请重试！" << std::endl;
        }
    }
}

void ConsoleUI::showMemberMenu() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- 会员管理模块 ---" << std::endl;
        std::cout << "1. 添加会员" << std::endl;
        std::cout << "2. 显示所有会员" << std::endl;
        std::cout << "3. 搜索与修改会员信息" << std::endl;
        std::cout << "4. 购买课程" << std::endl;
        std::cout << "0. 返回上级菜单" << std::endl;
        std::cout << "请选择: ";
        std::cin >> choice;

        switch (choice) {
            case 1: promptAddMember(); break;
            case 2: promptDisplayAllMembers(); break;
            case 3: promptReviseMemberInfo(); break;
            case 4: promptBuyCourse(); break;
            case 0: break;
            default: std::cout << "无效选择！" << std::endl;
        }
    }
}

void ConsoleUI::promptAddMember() {
    std::string id, name, phone;
    double balance;
    int memberType = 0;
    while (true) {
        std::cout << "请输入会员类型(1/2): ";
        std::cin >> memberType;
        
        if (std::cin.fail() || (memberType != 1 && memberType != 2)) {
            std::cout << "错误输入，请重新输入！" << std::endl;
            std::cin.clear(); //清除 std::cin 的错误状态标志
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); //清空输入缓冲区里的无效字符（如输入的中文字符）
        } else {
            break; 
        }
    }
    std::cout << "请输入身份证号: ";
    std::cin >> id;
    std::cout << "请输入姓名: ";
    std::cin >> name;
    std::cout << "请输入电话: ";
    std::cin >> phone;
    std::cout << "请输入初始充值金额: ";
    std::cin >> balance;

    memberManager_.addMember(memberType, id, name, phone, balance);
    std::cout << "添加成功!" << std::endl;
}

void ConsoleUI::promptDisplayAllMembers() {
    std::cout << "========= 会员列表 =========" << std::endl;
    for(const auto& member : memberManager_.getAllMembers()){
        member->displayInfo();
    }
    std::cout << "============================\n" << std::endl;
}

std::vector<Member*> ConsoleUI::promptSearchMember() {
    std::string keyword;
    std::vector<Member*> results;
    std::cout << "输入你想查找的关键词(卡号/身份证号/姓名): ";
    std::cin >> keyword;
    
    results = memberManager_.searchMembers(keyword);
    if(results.empty()){
        std::cout << "未找到相关信息" << std::endl;
    } else {
        std::cout << "找到" << results.size() << "条匹配结果:" << std::endl;
        int index = 1;
        for(auto memberptr : results){
            std::cout << index++ << ". ";
            memberptr->displayInfo();
        }
    }
    return results;
}

void ConsoleUI::promptReviseMemberInfo() {
    std::vector<Member*> results = promptSearchMember();
    if (results.empty()) return;

    int chosen;
    std::cout << "选择你要操作的对象序号: ";
    std::cin >> chosen;
    if(chosen < 1 || chosen > static_cast<int>(results.size())){
        std::cout << "输入错误" << std::endl;
        return;
    }
    Member* op_ptr = results[chosen - 1];

    std::cout << "请选择操作:\n1.修改姓名\n2.修改手机号\n3.修改身份证号\n4.充值\n5.退卡\n0.返回\n请选择: ";
    std::cin >> chosen;
    switch (chosen) {
        case 1: {
            std::string newName;
            std::cout << "输入新的姓名:"; std::cin >> newName;
            op_ptr->reviseName(newName);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 2: {
            std::string newPhone;
            std::cout << "输入新的手机号:"; std::cin >> newPhone;
            op_ptr->revisePhone(newPhone);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 3: {
            std::string newId;
            std::cout << "输入新的身份证号:"; std::cin >> newId;
            op_ptr->reviseId(newId);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 4: {
            double amount;
            std::cout << "输入充值金额: "; std::cin >> amount;
            if(op_ptr->recharge(amount)) std::cout << "成功,当前余额 " << op_ptr->getBalance() << " 元" << std::endl;
            else std::cerr << "充值失败!" << std::endl;
        } break;
        case 5: {
            if(memberManager_.deleteMember(op_ptr)) std::cout << "退卡成功!" << std::endl;
            else std::cout << "删除失败" << std::endl;
        } break;
        case 0: return;
    }
}

void ConsoleUI::promptBuyCourse() {
    std::cout << "--- 购买课程 ---" << std::endl;
    std::vector<Member*> members = promptSearchMember();
    if(members.empty()) return;
    int chosen;
    std::cout << "选择要购买课程的会员序号: ";
    std::cin >> chosen;
    if(chosen < 1 || chosen > static_cast<int>(members.size())){
        std::cout << "输入错误" << std::endl;
        return;
    }
    Member* member = members[chosen - 1];

    std::cout << "\n请选择课程：" << std::endl;
    promptDisplayAllCourses();
    std::string courseKeyword;
    std::cout << "输入想购买的课程关键词(名称/课程号/教练名称): ";
    std::cin >> courseKeyword;
    std::vector<Course*> courses = courseManager_.searchCourses(courseKeyword);
    if(courses.empty()){
        std::cout << "未找到相关课程" << std::endl;
        return;
    }
    std::cout << "找到" << courses.size() << "条匹配结果:" << std::endl;
    int index = 1;
    for(auto course : courses){
        std::cout << index++ << ". ";
        course->disPlayCourseInfo();
    }
    std::cout << "选择要购买的课程序号: ";
    std::cin >> chosen;
    if(chosen < 1 || chosen > static_cast<int>(courses.size())){
        std::cout << "输入错误" << std::endl;
        return;
    }
    Course* course = courses[chosen - 1];

    if(member->deductBalance(course->getPrice())){
        std::cout << "购买成功！扣除 " << course->getPrice() << " 元，当前余额: " << member->getBalance() << " 元" << std::endl;
    } else {
        std::cout << "余额不足，购买失败！" << std::endl;
    }
}

// ============= 课程 UI 模块 =============
void ConsoleUI::showCourseMenu() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- 课程管理模块 ---" << std::endl;
        std::cout << "1. 添加新课程" << std::endl;
        std::cout << "2. 显示所有课程" << std::endl;
        std::cout << "3. 搜索与修改/删除课程" << std::endl;
        std::cout << "0. 返回上级菜单" << std::endl;
        std::cout << "请选择: ";
        std::cin >> choice;

        switch (choice) {
            case 1: promptAddCourse(); break;
            case 2: promptDisplayAllCourses(); break;
            case 3: promptSearchAndReviseCourse(); break;
            case 0: break;
            default: std::cout << "无效选择！" << std::endl;
        }
    }
}

void ConsoleUI::promptAddCourse() {
    std::string name, coachName, coachId, courseNumber;
    double price;
    std::cout << "请输入课程名称: "; std::cin >> name;
    std::cout << "请输入课程号: "; std::cin >> courseNumber;
    std::cout << "请输入教练名称: "; std::cin >> coachName;
    std::cout << "请输入教练工号: "; std::cin >> coachId;
    std::cout << "请输入课程价格: "; std::cin >> price;

    if (courseManager_.addCourse(name, coachName, coachId, courseNumber, price)) {
        std::cout << "课程添加成功！" << std::endl;
    } else {
        std::cout << "课程添加失败！" << std::endl;
    }
}

void ConsoleUI::promptDisplayAllCourses() {
    std::cout << "========= 课程列表 =========" << std::endl;
    for (const auto& course : courseManager_.getAllCourses()) {
        course->disPlayCourseInfo();
    }
    std::cout << "============================\n" << std::endl;
}

void ConsoleUI::promptSearchAndReviseCourse() {
    std::string keyword;
    std::cout << "输入你想查找的课程关键词(名称/课程号/教练名称): ";
    std::cin >> keyword;
    std::vector<Course*> courses = courseManager_.searchCourses(keyword);
    if(courses.empty()){
        std::cout << "未找到相关信息" << std::endl;
        return;
    }
    std::cout << "找到" << courses.size() << "条匹配结果:" << std::endl;
    int index = 1;
    for(auto course : courses){
        std::cout << index++ << ". ";
        course->disPlayCourseInfo();
    }
    int chosen;
    std::cout << "选择你要操作的课程序号(输入0返回): ";
    std::cin >> chosen;
    if(chosen < 1 || chosen > static_cast<int>(courses.size())) return;
    Course* op_ptr = courses[chosen - 1];

    std::cout << "请选择操作:\n1.修改课程名称\n2.修改价格\n3.删除课程\n0.返回\n请选择: ";
    std::cin >> chosen;
    switch(chosen){
        case 1: {
            std::string newName;
            std::cout << "输入新的课程名称: "; std::cin >> newName;
            op_ptr->setName(newName);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 2: {
            double newPrice;
            std::cout << "输入新的课程价格: "; std::cin >> newPrice;
            op_ptr->setPrice(newPrice);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 3: {
            if(courseManager_.deleteCourse(op_ptr)) std::cout << "删除成功!" << std::endl;
            else std::cout << "删除失败" << std::endl;
        } break;
        case 0: return;
    }
}

// ============= 教练 UI 模块 =============
void ConsoleUI::showCoachMenu() {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- 教练管理模块 ---" << std::endl;
        std::cout << "1. 添加教练" << std::endl;
        std::cout << "2. 显示所有教练" << std::endl;
        std::cout << "3. 搜索与修改教练信息" << std::endl;
        std::cout << "0. 返回上级菜单" << std::endl;
        std::cout << "请选择: ";
        std::cin >> choice;

        switch (choice) {
            case 1: promptAddCoach(); break;
            case 2: promptDisplayAllCoaches(); break;
            case 3: promptSearchAndReviseCoach(); break;
            case 0: break;
            default: std::cout << "无效选择！" << std::endl;
        }
    }
}

void ConsoleUI::promptAddCoach() {
    std::string id, name, phone, coachId;
    std::cout << "请输入教练工号: "; std::cin >> coachId;
    std::cout << "请输入姓名: "; std::cin >> name;
    std::cout << "请输入电话: "; std::cin >> phone;
    std::cout << "请输入身份证号: "; std::cin >> id;

    if(coachManager_.addCoach(id, name, phone, coachId)){
        std::cout << "添加成功!" << std::endl;
    } else {
        std::cout << "添加失败!" << std::endl;
    }
}

void ConsoleUI::promptDisplayAllCoaches() {
    std::cout << "========= 教练列表 =========" << std::endl;
    for(const auto& coach : coachManager_.getAllCoaches()){
        coach->displayInfo();
    }
    std::cout << "============================\n" << std::endl;
}

void ConsoleUI::promptSearchAndReviseCoach() {
    std::string keyword;
    std::cout << "输入你想查找的关键词(工号/姓名/电话/身份证): ";
    std::cin >> keyword;
    std::vector<Coach*> coaches = coachManager_.searchCoaches(keyword);
    if(coaches.empty()){
        std::cout << "未找到相关信息" << std::endl;
        return;
    }
    std::cout << "找到" << coaches.size() << "条匹配结果:" << std::endl;
    int index = 1;
    for(auto coach : coaches){
        std::cout << index++ << ". ";
        coach->displayInfo();
    }
    int chosen;
    std::cout << "选择你要操作的教练序号(输入0返回): ";
    std::cin >> chosen;
    if(chosen < 1 || chosen > static_cast<int>(coaches.size())) return;
    Coach* op_ptr = coaches[chosen - 1];

    std::cout << "请选择操作:\n1.修改姓名\n2.修改手机号\n3.修改身份证号\n4.删除教练\n0.返回\n请选择: ";
    std::cin >> chosen;
    switch(chosen){
        case 1: {
            std::string newName;
            std::cout << "输入新的姓名:"; std::cin >> newName;
            op_ptr->reviseName(newName);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 2: {
            std::string newPhone;
            std::cout << "输入新的手机号:"; std::cin >> newPhone;
            op_ptr->revisePhone(newPhone);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 3: {
            std::string newId;
            std::cout << "输入新的身份证号:"; std::cin >> newId;
            op_ptr->reviseId(newId);
            std::cout << "修改成功！" << std::endl;
        } break;
        case 4: {
            if(coachManager_.deleteCoach(op_ptr)) std::cout << "删除成功!" << std::endl;
            else std::cout << "删除失败" << std::endl;
        } break;
        case 0: return;
    }
}


void ConsoleUI::saveData() {
    sqlite3* db;
    char* zErrMsg = 0;
    int rc = sqlite3_open("gym.db", &db);
    if (rc) {
        std::cerr << "Can't open database: " << sqlite3_errmsg(db) << "\n";
        return;
    }

    const char* sql = "CREATE TABLE IF NOT EXISTS members (memberId TEXT, id TEXT, name TEXT, phone TEXT, balance REAL);"
                      "CREATE TABLE IF NOT EXISTS courses (name TEXT, coachName TEXT, coachId TEXT, courseNum TEXT, price REAL);"
                      "CREATE TABLE IF NOT EXISTS coaches (id TEXT, name TEXT, phone TEXT, coachId TEXT);"
                      "DELETE FROM members;"
                      "DELETE FROM courses;"
                      "DELETE FROM coaches;";
    rc = sqlite3_exec(db, sql, 0, 0, &zErrMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << zErrMsg << "\n";
        sqlite3_free(zErrMsg);
    }

    sqlite3_stmt* stmt;
    const char* insertMemberSql = "INSERT INTO members (memberId, id, name, phone, balance) VALUES (?, ?, ?, ?, ?);";
    sqlite3_prepare_v2(db, insertMemberSql, -1, &stmt, 0);
    for (const auto& member : memberManager_.getAllMembers()) {
        sqlite3_bind_text(stmt, 1, member->getMemberId().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, member->getId().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, member->getName().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, member->getPhone().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 5, member->getBalance());
        sqlite3_step(stmt);
        sqlite3_reset(stmt);
    }
    sqlite3_finalize(stmt);

    const char* insertCourseSql = "INSERT INTO courses (name, coachName, coachId, courseNum, price) VALUES (?, ?, ?, ?, ?);";
    sqlite3_prepare_v2(db, insertCourseSql, -1, &stmt, 0);
    for (const auto& course : courseManager_.getAllCourses()) {
        sqlite3_bind_text(stmt, 1, course->getName().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, course->getCoachName().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, course->getCoachId().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, course->getCourseNumber().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 5, course->getPrice());
        sqlite3_step(stmt);
        sqlite3_reset(stmt);
    }
    sqlite3_finalize(stmt);

    const char* insertCoachSql = "INSERT INTO coaches (id, name, phone, coachId) VALUES (?, ?, ?, ?);";
    sqlite3_prepare_v2(db, insertCoachSql, -1, &stmt, 0);
    for (const auto& coach : coachManager_.getAllCoaches()) {
        sqlite3_bind_text(stmt, 1, coach->getId().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, coach->getName().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, coach->getPhone().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, coach->getCoachId().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_reset(stmt);
    }
    sqlite3_finalize(stmt);

    sqlite3_close(db);
    std::cout << "数据保存成功！" << std::endl;
}

void ConsoleUI::loadData() {
    sqlite3* db;
    int rc = sqlite3_open("gym.db", &db);
    if (rc) {
        return;
    }

    const char* sql = "CREATE TABLE IF NOT EXISTS members (memberId TEXT, id TEXT, name TEXT, phone TEXT, balance REAL);"
                      "CREATE TABLE IF NOT EXISTS courses (name TEXT, coachName TEXT, coachId TEXT, courseNum TEXT, price REAL);"
                      "CREATE TABLE IF NOT EXISTS coaches (id TEXT, name TEXT, phone TEXT, coachId TEXT);";
    sqlite3_exec(db, sql, 0, 0, 0);

    sqlite3_stmt* stmt;
    rc = sqlite3_prepare_v2(db, "SELECT memberId, id, name, phone, balance FROM members;", -1, &stmt, 0);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* c_mId = (const char*)sqlite3_column_text(stmt, 0);
            const char* c_id = (const char*)sqlite3_column_text(stmt, 1);
            const char* c_name = (const char*)sqlite3_column_text(stmt, 2);
            const char* c_phone = (const char*)sqlite3_column_text(stmt, 3);
            std::string mId = c_mId ? c_mId : "";
            std::string id = c_id ? c_id : "";
            std::string name = c_name ? c_name : "";
            std::string phone = c_phone ? c_phone : "";
            double balance = sqlite3_column_double(stmt, 4);
            memberManager_.loadExistingMember(mId, id, name, phone, balance);
        }
    }
    sqlite3_finalize(stmt);

    rc = sqlite3_prepare_v2(db, "SELECT name, coachName, coachId, courseNum, price FROM courses;", -1, &stmt, 0);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* c_name = (const char*)sqlite3_column_text(stmt, 0);
            const char* c_coachName = (const char*)sqlite3_column_text(stmt, 1);
            const char* c_coachId = (const char*)sqlite3_column_text(stmt, 2);
            const char* c_courseNum = (const char*)sqlite3_column_text(stmt, 3);
            std::string name = c_name ? c_name : "";
            std::string coachName = c_coachName ? c_coachName : "";
            std::string coachId = c_coachId ? c_coachId : "";
            std::string courseNum = c_courseNum ? c_courseNum : "";
            double price = sqlite3_column_double(stmt, 4);
            courseManager_.addCourse(name, coachName, coachId, courseNum, price);
        }
    }
    sqlite3_finalize(stmt);

    rc = sqlite3_prepare_v2(db, "SELECT id, name, phone, coachId FROM coaches;", -1, &stmt, 0);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* c_id = (const char*)sqlite3_column_text(stmt, 0);
            const char* c_name = (const char*)sqlite3_column_text(stmt, 1);
            const char* c_phone = (const char*)sqlite3_column_text(stmt, 2);
            const char* c_coachId = (const char*)sqlite3_column_text(stmt, 3);
            std::string id = c_id ? c_id : "";
            std::string name = c_name ? c_name : "";
            std::string phone = c_phone ? c_phone : "";
            std::string coachId = c_coachId ? c_coachId : "";
            coachManager_.addCoach(id, name, phone, coachId);
        }
    }
    sqlite3_finalize(stmt);

    sqlite3_close(db);
    std::cout << "数据加载成功！" << std::endl;
}
