#pragma once

#include "Database.hpp"
#include "Student.hpp"

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace sis {

class DuplicateStudentError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class StudentNotFoundError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct StudentUpdate {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;

    bool hasAnyField() const {
        return name.has_value() || surname.has_value() ||
               department.has_value() || email.has_value();
    }
};

class StudentRepository {
public:
    explicit StudentRepository(Database& db);

    void addStudent(const Student& student);
    void addStudentsBatch(const std::vector<Student>& students);
    std::vector<Student> listStudents();
    std::optional<Student> findStudentById(int id);
    Student updateStudent(int id, const StudentUpdate& update);
    void deleteStudent(int id);

private:
    Database& db_;
};

} // namespace sis
