#include "Database.hpp"
#include "Logger.hpp"
#include "Student.hpp"
#include "StudentRepository.hpp"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace sis;

namespace {

int g_passed = 0;
int g_failed = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

void cleanupTestIds(Database& db, const std::vector<int>& ids) {
    pqxx::work txn(db.connection());
    for (int id : ids) {
        txn.exec("DELETE FROM students WHERE id = " + std::to_string(id));
    }
    txn.commit();
}

void runTest(const std::string& name, const std::function<void()>& fn) {
    try {
        fn();
        std::cout << "[PASS] " << name << "\n";
        ++g_passed;
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] " << name << " -> " << ex.what() << "\n";
        ++g_failed;
    }
}

} // namespace

int main() {
    Logger::instance().configure("", LogLevel::ERROR);
    std::cout << "=== Running SIS PostgreSQL Integration Tests ===\n";

    DbConfig cfg = Database::loadConfigFromEnv();
    Database db(cfg);
    db.ensureSchema();
    StudentRepository repo(db);

    const std::vector<int> testIds = {90001, 90002, 90003, 90004};
    cleanupTestIds(db, testIds);

    runTest("testDbConnectionAndSchema", [&]() {
        expect(db.isOpen(), "database connection must be open");
    });

    runTest("testCrudAddAndReadStudent", [&]() {
        Student s{90001, "Ali", "Yilmaz", "CSE", "ali.test90001@school.edu"};
        repo.addStudent(s);

        auto fetched = repo.findStudentById(90001);
        expect(fetched.has_value(), "inserted student must be found");
        expect(*fetched == s, "fetched student must match inserted record");

        auto all = repo.listStudents();
        bool foundInList = false;
        for (const auto& item : all) {
            if (item.id == 90001) foundInList = true;
        }
        expect(foundInList, "inserted student must appear in listStudents()");
    });

    runTest("testCrudUpdateStudentPartial", [&]() {
        StudentUpdate upd;
        upd.email = "ali.updated90001@school.edu";
        upd.department = "Software Engineering";

        Student updated = repo.updateStudent(90001, upd);
        expect(updated.name == "Ali", "name should remain unchanged");
        expect(updated.surname == "Yilmaz", "surname should remain unchanged");
        expect(updated.department == "Software Engineering", "department should be updated");
        expect(updated.email == "ali.updated90001@school.edu", "email should be updated");
    });

    runTest("testDuplicateIdAndEmailRejected", [&]() {
        bool caughtDupId = false;
        try {
            repo.addStudent({90001, "Other", "Person", "EE", "other90001@school.edu"});
        } catch (const DuplicateStudentError&) {
            caughtDupId = true;
        }
        expect(caughtDupId, "duplicate student ID must throw DuplicateStudentError");

        bool caughtDupEmail = false;
        try {
            repo.addStudent({90002, "Other", "Person", "EE", "ali.updated90001@school.edu"});
        } catch (const DuplicateStudentError&) {
            caughtDupEmail = true;
        }
        expect(caughtDupEmail, "duplicate student email must throw DuplicateStudentError");
    });

    runTest("testBatchTransactionRollbackAtomicity", [&]() {
        // 90003 is brand new, 90001 already exists -> entire batch transaction MUST roll back!
        bool caughtRollback = false;
        try {
            repo.addStudentsBatch({
                {90003, "Rollback", "Check", "CSE", "rollback90003@school.edu"},
                {90001, "Collision", "User", "CSE", "collision90001@school.edu"}
            });
        } catch (const DuplicateStudentError&) {
            caughtRollback = true;
        }
        expect(caughtRollback, "colliding batch insert must throw DuplicateStudentError");

        auto shouldNotExist = repo.findStudentById(90003);
        expect(!shouldNotExist.has_value(),
               "student 90003 must NOT exist after transaction rollback");
    });

    runTest("testCrudDeleteAndNotFound", [&]() {
        repo.deleteStudent(90001);
        expect(!repo.findStudentById(90001).has_value(), "deleted student must no longer exist");

        bool caughtNotFound = false;
        try {
            repo.deleteStudent(90001);
        } catch (const StudentNotFoundError&) {
            caughtNotFound = true;
        }
        expect(caughtNotFound, "deleting non-existent student must throw StudentNotFoundError");
    });

    cleanupTestIds(db, testIds);

    std::cout << "\nIntegration Tests Summary: " << g_passed << " passed, "
              << g_failed << " failed.\n";
    return (g_failed == 0) ? 0 : 1;
}
