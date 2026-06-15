#pragma once
#include "../Managers/MemberManager.h"
#include "../Managers/CourseManager.h"
#include "../Managers/CoachManager.h"
#include <vector>
#include <string>

class ConsoleUI {
private:
    MemberManager memberManager_;
    CourseManager courseManager_;
    CoachManager coachManager_;

public:
    ConsoleUI() = default;
    ~ConsoleUI() = default;

    void showMainMenu(); // 系统主循环菜单

    // ------ 会员交互模块 ------
    void showMemberMenu();
    void promptAddMember();
    void promptDisplayAllMembers();
    std::vector<Member*> promptSearchMember();
    void promptReviseMemberInfo();
    void promptBuyCourse(); // 会员购买课程（扣费）

    // ------ 课程交互模块 ------
    void showCourseMenu();
    void promptAddCourse();
    void promptDisplayAllCourses();
    void promptSearchAndReviseCourse(); // 搜索及修改/删除课程

    // ------ 教练交互模块 ------
    void showCoachMenu();
    void promptAddCoach();
    void promptDisplayAllCoaches();
    void promptSearchAndReviseCoach(); // 搜索及修改/删除教练

    // ------ 数据持久化 ------
    void loadData();
    void saveData();
};