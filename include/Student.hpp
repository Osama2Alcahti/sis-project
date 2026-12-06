#pragma once

#include <string>

namespace sis {

struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;

    bool operator==(const Student& other) const {
        return id == other.id &&
               name == other.name &&
               surname == other.surname &&
               department == other.department &&
               email == other.email;
    }
};

} // namespace sis
