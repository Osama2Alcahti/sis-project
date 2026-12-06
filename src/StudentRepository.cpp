#include "StudentRepository.hpp"
#include "Logger.hpp"
#include "Validator.hpp"

#include <pqxx/version>

namespace sis {

namespace {

template <typename Txn, typename... Args>
pqxx::result execParameterized(Txn& txn, const char* sql, const Args&... args) {
#if (PQXX_VERSION_MAJOR > 7) || (PQXX_VERSION_MAJOR == 7 && PQXX_VERSION_MINOR >= 10)
    return txn.exec(sql, pqxx::params{args...});
#else
    return txn.exec_params(sql, args...);
#endif
}

Student rowToStudent(const pqxx::row& row) {
    Student s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.surname = row["surname"].as<std::string>();
    s.department = row["department"].as<std::string>();
    s.email = row["email"].as<std::string>();
    return s;
}

} // namespace

StudentRepository::StudentRepository(Database& db) : db_(db) {}

void StudentRepository::addStudent(const Student& student) {
    Student clean{
        student.id,
        Validator::trim(student.name),
        Validator::trim(student.surname),
        Validator::trim(student.department),
        Validator::trim(student.email)
    };

    auto validation = Validator::validateStudent(clean);
    if (!validation.valid) {
        Logger::instance().warn("Validation failed on addStudent: " + validation.error);
        throw ValidationError(validation.error);
    }

    pqxx::work txn(db_.connection());
    try {
        execParameterized(
            txn,
            "INSERT INTO students (id, name, surname, department, email) "
            "VALUES ($1, $2, $3, $4, $5)",
            clean.id, clean.name, clean.surname, clean.department, clean.email);
        txn.commit();
        Logger::instance().info("Added student ID=" + std::to_string(clean.id) +
                                " (" + clean.name + " " + clean.surname + ")");
    } catch (const pqxx::unique_violation& ex) {
        txn.abort();
        Logger::instance().error("Duplicate student on add (ID=" + std::to_string(clean.id) +
                                 ", email=" + clean.email + "): " + ex.what());
        throw DuplicateStudentError(
            "Student with ID " + std::to_string(clean.id) +
            " or email '" + clean.email + "' already exists.");
    } catch (const std::exception& ex) {
        txn.abort();
        Logger::instance().error(std::string("Transaction rolled back in addStudent: ") + ex.what());
        throw;
    }
}

void StudentRepository::addStudentsBatch(const std::vector<Student>& students) {
    if (students.empty()) {
        return;
    }

    std::vector<Student> cleaned;
    cleaned.reserve(students.size());
    for (const auto& s : students) {
        Student clean{
            s.id,
            Validator::trim(s.name),
            Validator::trim(s.surname),
            Validator::trim(s.department),
            Validator::trim(s.email)
        };
        auto validation = Validator::validateStudent(clean);
        if (!validation.valid) {
            Logger::instance().warn("Validation failed in addStudentsBatch: " + validation.error);
            throw ValidationError(validation.error);
        }
        cleaned.push_back(std::move(clean));
    }

    pqxx::work txn(db_.connection());
    try {
        for (const auto& clean : cleaned) {
            execParameterized(
                txn,
                "INSERT INTO students (id, name, surname, department, email) "
                "VALUES ($1, $2, $3, $4, $5)",
                clean.id, clean.name, clean.surname, clean.department, clean.email);
        }
        txn.commit();
        Logger::instance().info("Batch added " + std::to_string(cleaned.size()) + " student(s).");
    } catch (const pqxx::unique_violation& ex) {
        txn.abort();
        Logger::instance().error(std::string("Batch insert rolled back due to unique constraint: ") + ex.what());
        throw DuplicateStudentError("Batch insert aborted: duplicate student ID or email encountered.");
    } catch (const std::exception& ex) {
        txn.abort();
        Logger::instance().error(std::string("Batch insert rolled back: ") + ex.what());
        throw;
    }
}

std::vector<Student> StudentRepository::listStudents() {
    pqxx::read_transaction txn(db_.connection());
    pqxx::result rows = txn.exec(
        "SELECT id, name, surname, department, email "
        "FROM students ORDER BY id ASC");

    std::vector<Student> students;
    students.reserve(rows.size());
    for (const auto& row : rows) {
        students.push_back(rowToStudent(row));
    }
    txn.commit();
    Logger::instance().info("Listed " + std::to_string(students.size()) + " student(s).");
    return students;
}

std::optional<Student> StudentRepository::findStudentById(int id) {
    if (id <= 0) {
        throw ValidationError("Student ID must be a positive integer.");
    }

    pqxx::read_transaction txn(db_.connection());
    pqxx::result rows = execParameterized(
        txn,
        "SELECT id, name, surname, department, email FROM students WHERE id = $1",
        id);
    txn.commit();

    if (rows.empty()) {
        return std::nullopt;
    }
    return rowToStudent(rows[0]);
}

Student StudentRepository::updateStudent(int id, const StudentUpdate& update) {
    if (id <= 0) {
        throw ValidationError("Student ID must be a positive integer.");
    }
    if (!update.hasAnyField()) {
        throw ValidationError(
            "At least one field (--name, --surname, --dept, or --email) must be provided for update.");
    }

    if (update.name.has_value()) {
        auto res = Validator::validateNonEmptyField("name", *update.name);
        if (!res.valid) throw ValidationError(res.error);
    }
    if (update.surname.has_value()) {
        auto res = Validator::validateNonEmptyField("surname", *update.surname);
        if (!res.valid) throw ValidationError(res.error);
    }
    if (update.department.has_value()) {
        auto res = Validator::validateNonEmptyField("department", *update.department);
        if (!res.valid) throw ValidationError(res.error);
    }
    if (update.email.has_value()) {
        auto res = Validator::validateEmail(*update.email);
        if (!res.valid) throw ValidationError(res.error);
    }

    pqxx::work txn(db_.connection());
    try {
        pqxx::result existing = execParameterized(
            txn,
            "SELECT id, name, surname, department, email "
            "FROM students WHERE id = $1 FOR UPDATE",
            id);

        if (existing.empty()) {
            txn.abort();
            Logger::instance().warn("Update failed: student ID=" + std::to_string(id) + " not found.");
            throw StudentNotFoundError("Student with ID " + std::to_string(id) + " not found.");
        }

        Student updated = rowToStudent(existing[0]);
        if (update.name.has_value())       updated.name = Validator::trim(*update.name);
        if (update.surname.has_value())    updated.surname = Validator::trim(*update.surname);
        if (update.department.has_value()) updated.department = Validator::trim(*update.department);
        if (update.email.has_value())      updated.email = Validator::trim(*update.email);

        execParameterized(
            txn,
            "UPDATE students "
            "SET name = $2, surname = $3, department = $4, email = $5, updated_at = NOW() "
            "WHERE id = $1",
            updated.id, updated.name, updated.surname, updated.department, updated.email);

        txn.commit();
        Logger::instance().info("Updated student ID=" + std::to_string(updated.id));
        return updated;
    } catch (const StudentNotFoundError&) {
        throw;
    } catch (const pqxx::unique_violation& ex) {
        txn.abort();
        Logger::instance().error("Duplicate email on update for ID=" + std::to_string(id) +
                                 ": " + ex.what());
        throw DuplicateStudentError("Cannot update student: email address is already in use.");
    } catch (const std::exception& ex) {
        txn.abort();
        Logger::instance().error(std::string("Transaction rolled back in updateStudent: ") + ex.what());
        throw;
    }
}

void StudentRepository::deleteStudent(int id) {
    if (id <= 0) {
        throw ValidationError("Student ID must be a positive integer.");
    }

    pqxx::work txn(db_.connection());
    try {
        pqxx::result res = execParameterized(
            txn,
            "DELETE FROM students WHERE id = $1",
            id);

        if (res.affected_rows() == 0) {
            txn.abort();
            Logger::instance().warn("Delete failed: student ID=" + std::to_string(id) + " not found.");
            throw StudentNotFoundError("Student with ID " + std::to_string(id) + " not found.");
        }

        txn.commit();
        Logger::instance().info("Deleted student ID=" + std::to_string(id));
    } catch (const StudentNotFoundError&) {
        throw;
    } catch (const std::exception& ex) {
        txn.abort();
        Logger::instance().error(std::string("Transaction rolled back in deleteStudent: ") + ex.what());
        throw;
    }
}

} // namespace sis
