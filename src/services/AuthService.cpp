#include "AuthService.h"
#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/kdf.h>
#include <openssl/rand.h>
#include <memory>
#include <stdexcept>

namespace {
// 将字节序列转换成十六进制字符串.
std::string hex(const unsigned char* bytes, size_t length) {
    const char digits[] = "0123456789abcdef";
    std::string result;
    for (size_t i = 0; i < length; ++i) {
        result += digits[bytes[i] >> 4];
        result += digits[bytes[i] & 15];
    }
    return result;
}

// 生成用于密码盐或会话令牌的随机字符串.
std::string randomHex() {
    unsigned char bytes[32];
    if (RAND_bytes(bytes, sizeof(bytes)) != 1) throw std::logic_error("随机数生成失败");
    return hex(bytes, sizeof(bytes));
}

// 每个账号使用独立随机盐. 版本标记对应 64 MiB, 3 次迭代, 1 条通道.
// 使用 Argon2id 计算带盐的密码哈希.
std::string hashPassword(std::string password, std::string salt) {
    std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)> kdf(
        EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr), EVP_KDF_free);
    if (!kdf) throw std::logic_error("OpenSSL 不支持 Argon2id");
    std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)> ctx(
        EVP_KDF_CTX_new(kdf.get()), EVP_KDF_CTX_free);
    uint32_t memory = 65536, rounds = 3, lanes = 1;
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_PASSWORD, password.data(), password.size()),
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_SALT, salt.data(), salt.size()),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, &memory),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, &rounds),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, &lanes),
        OSSL_PARAM_construct_end()
    };
    unsigned char digest[32];
    if (!ctx || EVP_KDF_derive(ctx.get(), digest, sizeof(digest), params) != 1)
        throw std::logic_error("密码处理失败");
    return "argon2id-v1$" + salt + "$" + hex(digest, sizeof(digest));
}
} // namespace

// 校验管理员账号和密码, 保存用户名及密码哈希.
void AuthService::createAdmin(const std::string& name, const std::string& password) {
    if (name.empty() || name.size() > 64 || name.find_first_of(" \t\n\r") != std::string::npos)
        throw std::invalid_argument("用户名不能为空, 含空格或超过64字节");
    if (password.size() < 4 || password.size() > 256 || password.find_first_not_of(" \t") == std::string::npos)
        throw std::invalid_argument("密码需要4至256字节, 且不能全为空格");
    if (admins_.findByUsername(name)) throw std::invalid_argument("管理员已存在");
    admins_.insert({name, hashPassword(password, randomHex())});
}

// 验证管理员凭据, 登录成功后创建会话并返回令牌.
std::string AuthService::login(const std::string& name, const std::string& password) {
    auto now = Clock::now();
    if (now < retryAfter_) throw std::runtime_error("尝试次数过多, 请稍后重试");
    auto admin = admins_.findByUsername(name);
    auto saved = admin ? admin->passwordHash : std::string();
    auto salt = saved.starts_with("argon2id-v1$") ? saved.substr(12, 64) : randomHex();
    auto candidate = hashPassword(password, salt);
    if (!admin || saved.size() != candidate.size() ||
        CRYPTO_memcmp(saved.data(), candidate.data(), saved.size()) != 0) {
        if (++failures_ >= 5) {
            retryAfter_ = now + std::chrono::seconds(30);
            failures_ = 0;
        }
        return {};
    }
    failures_ = 0;
    std::erase_if(sessions_, [now](const auto& item) { return now >= item.second.expires; });
    auto token = randomHex();
    sessions_[token] = {name, now + std::chrono::seconds(lifetime)};
    return token;
}

// 根据令牌查询管理员用户名, 会话无效或过期时返回空字符串.
std::string AuthService::currentUser(const std::string& token) {
    auto it = sessions_.find(token);
    if (it == sessions_.end()) return {};
    if (Clock::now() >= it->second.expires) {
        sessions_.erase(it);
        return {};
    }
    return it->second.username;
}

// 注销指定令牌对应的会话.
void AuthService::logout(const std::string& token) {
    sessions_.erase(token);
}
