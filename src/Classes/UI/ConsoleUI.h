#pragma once
#include "GymDatabase.h"

class ConsoleUI {
    GymDatabase db;
    void manage(int section);
    void accounts();
    void schedule();
    void bookings();
    void listSessions();
    void listBookings(const std::string& card);
    void listCredits(const std::string& card);
public:
    void showMainMenu();
};
