#include "Validator.hpp"

#include <cctype>
#include <climits>
#include <regex>
#include <stdexcept>

namespace sis {

std::string Validator::trim(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

ValidationResult Validator::parsePositiveId(const std::string& raw, int& outId) {
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) {
        return ValidationResult::fail("Student ID cannot be empty.");
    }

    for (unsigned char ch : trimmed) {
        if (!std::isdigit(ch)) {
            return ValidationResult::fail("Student ID must be a positive integer (got '" + raw + "').");
        }
    }

    try {
        std::size_t pos = 0;
        long long parsed = std::stoll(trimmed, &pos);
        if (pos != trimmed.size() || parsed <= 0 || parsed > INT_MAX) {
            return ValidationResult::fail("Student ID must be between 1 and " + std::to_string(INT_MAX) + ".");
        }
        outId = static_cast<int>(parsed);
        return ValidationResult::ok();
    } catch (const std::exception&) {
        return ValidationResult::fail("Student ID is out of valid integer range.");
    }
}

ValidationResult Validator::validateNonEmptyField(const std::string& fieldName,
                                                  const std::string& value,
                                                  std::size_t maxLength) {
    const std::string trimmed = trim(value);
    if (trimmed.empty()) {
        return ValidationResult::fail("Field '" + fieldName + "' cannot be empty.");
    }
    if (trimmed.size() > maxLength) {
        return ValidationResult::fail("Field '" + fieldName + "' exceeds maximum length of " +
                                      std::to_string(maxLength) + " characters.");
    }
    return ValidationResult::ok();
}

ValidationResult Validator::validateEmail(const std::string& email) {
    const std::string trimmed = trim(email);
    if (trimmed.empty()) {
        return ValidationResult::fail("Email cannot be empty.");
    }
    if (trimmed.size() > 255) {
        return ValidationResult::fail("Email exceeds maximum length of 255 characters.");
    }

    static const std::regex kEmailRegex(
        R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)");
    if (!std::regex_match(trimmed, kEmailRegex)) {
        return ValidationResult::fail("Invalid email address format: '" + email + "'.");
    }
    return ValidationResult::ok();
}

ValidationResult Validator::validateStudent(const Student& student) {
    if (student.id <= 0) {
        return ValidationResult::fail("Student ID must be a positive integer.");
    }
    auto res = validateNonEmptyField("name", student.name, 100);
    if (!res.valid) return res;

    res = validateNonEmptyField("surname", student.surname, 100);
    if (!res.valid) return res;

    res = validateNonEmptyField("department", student.department, 100);
    if (!res.valid) return res;

    return validateEmail(student.email);
}

} // namespace sis
