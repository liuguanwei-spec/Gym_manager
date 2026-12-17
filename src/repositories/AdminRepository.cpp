#include "AdminRepository.h"

std::optional<Admin> AdminRepository::findByUsername(const std::string& username) {
    auto rows = db_.query("SELECT username, password_hash FROM admin WHERE username = " + db_.quote(username));
    if (rows.empty()) return std::nullopt;
    return Admin{rows.front()[0], rows.front()[1]};
}

void AdminRepository::insert(const Admin& admin) {
    db_.execute("INSERT INTO admin(username, password_hash) VALUES (" +
                db_.quote(admin.username) + ", " + db_.quote(admin.passwordHash) + ")");
}
