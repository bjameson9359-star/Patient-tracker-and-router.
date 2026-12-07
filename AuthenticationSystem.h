#pragma once
#include <array>
#include <memory>
#include <string>
#include <vector>

class AuthenticationSystem {
    struct User { std::string name; std::array<unsigned char,16> salt; std::array<unsigned char,32> hash; int failures=0; bool locked=false; std::unique_ptr<User> next; };
    std::vector<std::unique_ptr<User>> buckets;
    std::string pepper;
    std::string storagePath;
    std::string error;
    User* find(const std::string& name) const;
    bool hashPassword(const std::string& password,const std::array<unsigned char,16>& salt,std::array<unsigned char,32>& hash) const;
    bool load();
    bool save() const;
public:
    explicit AuthenticationSystem(std::string pepper,std::string storagePath="nurse_route_accounts.dat");
    std::string registerUser(const std::string& name,const std::string& password);
    bool loginUser(const std::string& name,const std::string& password);
    bool unlockUser(const std::string& name);
    const std::string& lastError() const { return error; }
};
