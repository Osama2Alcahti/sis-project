#pragma once

#include "Student.hpp"

#include <cstddef>
#include <string>

namespace sis {

struct ValidationResult {
    bool valid = true;
    std::string error;

    static ValidationResult ok() { return {true, ""}; }
    static ValidationResult fail(const std::string& msg) { return {false, msg}; }
};

class Validator {
public:
    static std::string trim(const std::string& value);
    static ValidationResult parsePositiveId(const std::string& raw, int& outId);
    static ValidationResult validateNonEmptyField(const std::string& fieldName,
                                                  const std::string& value,
                                                  std::size_t maxLength = 100);
    static ValidationResult validateEmail(const std::string& email);
    static ValidationResult validateStudent(const Student& student);
};

} // namespace sis
