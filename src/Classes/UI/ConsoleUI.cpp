#include "ConsoleUI.h"
#include <iostream>
#include <fstream>
#include <sstream>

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
    std::cout << "请输入会员类型(例如1): ";
    std::cin >> memberType;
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

// ============= 数据持久化 =============
void ConsoleUI::saveData() {
    std::ofstream memFile("members.txt");
    if(memFile.is_open()){
        for(const auto& member : memberManager_.getAllMembers()){
            memFile << member->getMemberId() << " " << member->getId() << " " << member->getName() << " " << member->getPhone() << " " << member->getBalance() << "\n";
        }
        memFile.close();
    }
    std::ofstream courseFile("courses.txt");
    if(courseFile.is_open()){
        for(const auto& course : courseManager_.getAllCourses()){
            courseFile << course->getName() << " " << course->getCoachName() << " " << course->getCoachId() << " " << course->getCourseNumber() << " " << course->getPrice() << "\n";
        }
        courseFile.close();
    }
    std::ofstream coachFile("coaches.txt");
    if(coachFile.is_open()){
        for(const auto& coach : coachManager_.getAllCoaches()){
            coachFile << coach->getId() << " " << coach->getName() << " " << coach->getPhone() << " " << coach->getCoachId() << "\n";
        }
        coachFile.close();
    }
    std::cout << "数据保存成功！" << std::endl;
}

void ConsoleUI::loadData() {
    std::ifstream memFile("members.txt");
    if(memFile.is_open()){
        std::string mId, id, name, phone;
        double balance;
        while(memFile >> mId >> id >> name >> phone >> balance){
            memberManager_.loadExistingMember(mId, id, name, phone, balance);
        }
        memFile.close();
    }
    std::ifstream courseFile("courses.txt");
    if(courseFile.is_open()){
        std::string name, coachName, coachId, courseNum;
        double price;
        while(courseFile >> name >> coachName >> coachId >> courseNum >> price){
            courseManager_.addCourse(name, coachName, coachId, courseNum, price);
        }
        courseFile.close();
    }
    std::ifstream coachFile("coaches.txt");
    if(coachFile.is_open()){
        std::string id, name, phone, coachId;
        while(coachFile >> id >> name >> phone >> coachId){
            coachManager_.addCoach(id, name, phone, coachId);
        }
        coachFile.close();
    }
    std::cout << "数据加载成功！" << std::endl;
}
