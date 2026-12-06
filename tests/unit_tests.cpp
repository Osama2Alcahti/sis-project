#include "Cli.hpp"
#include "Logger.hpp"
#include "Student.hpp"
#include "Validator.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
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

void testValidatorValidPositiveId() {
    int id = 0;
    expect(Validator::parsePositiveId("1001", id).valid, "1001 should be valid");
    expect(id == 1001, "parsed id should equal 1001");

    expect(Validator::parsePositiveId("  42  ", id).valid, "trimmed 42 should be valid");
    expect(id == 42, "parsed id should equal 42");
}

void testValidatorRejectsInvalidIds() {
    int id = 0;
    expect(!Validator::parsePositiveId("", id).valid, "empty ID must fail");
    expect(!Validator::parsePositiveId("0", id).valid, "zero ID must fail");
    expect(!Validator::parsePositiveId("-5", id).valid, "negative ID must fail");
    expect(!Validator::parsePositiveId("10abc", id).valid, "alphanumeric ID must fail");
    expect(!Validator::parsePositiveId("99999999999999999999", id).valid, "overflow ID must fail");
}

void testValidatorEmailFormats() {
    expect(Validator::validateEmail("ali@school.edu").valid, "standard school email valid");
    expect(Validator::validateEmail("osama.alchati@stu.fbu.edu.tr").valid, "multi-level domain valid");
    expect(Validator::validateEmail("user+tag_1@sub.domain.org").valid, "plus tag email valid");

    expect(!Validator::validateEmail("").valid, "empty email invalid");
    expect(!Validator::validateEmail("plainaddress").valid, "missing @ invalid");
    expect(!Validator::validateEmail("user@domain").valid, "missing TLD invalid");
    expect(!Validator::validateEmail("user name@school.edu").valid, "space in email invalid");
}

void testValidatorNonEmptyAndTrim() {
    expect(Validator::trim("  hello world \t\n") == "hello world", "trim strips whitespace");
    expect(Validator::trim("   ").empty(), "whitespace-only trims to empty");

    expect(Validator::validateNonEmptyField("name", "Ali").valid, "valid name");
    expect(!Validator::validateNonEmptyField("name", "   ").valid, "blank name must fail");
    expect(!Validator::validateNonEmptyField("name", std::string(101, 'a'), 100).valid,
           "overlong name must fail");
}

void testValidatorFullStudent() {
    Student valid{1001, "Ali", "Yilmaz", "CSE", "ali@school.edu"};
    expect(Validator::validateStudent(valid).valid, "valid student should pass");

    Student badId{0, "Ali", "Yilmaz", "CSE", "ali@school.edu"};
    expect(!Validator::validateStudent(badId).valid, "student with ID=0 should fail");

    Student badEmail{1001, "Ali", "Yilmaz", "CSE", "not-an-email"};
    expect(!Validator::validateStudent(badEmail).valid, "student with bad email should fail");
}

void testCliParseAddValid() {
    auto cmd = Cli::parseArgs({
        "add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz",
        "--dept", "CSE", "--email", "ali@school.edu"
    });
    expect(cmd.type == CommandType::Add, "command should be Add");
    expect(cmd.student.id == 1001, "student ID should be 1001");
    expect(cmd.student.name == "Ali", "student name should be Ali");
    expect(cmd.student.surname == "Yilmaz", "student surname should be Yilmaz");
    expect(cmd.student.department == "CSE", "student dept should be CSE");
    expect(cmd.student.email == "ali@school.edu", "student email should match");
}

void testCliParseAddInvalid() {
    auto missingEmail = Cli::parseArgs({
        "add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept", "CSE"
    });
    expect(missingEmail.type == CommandType::Invalid, "add without email must be invalid");

    auto unknownFlag = Cli::parseArgs({
        "add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz",
        "--dept", "CSE", "--email", "ali@school.edu", "--unknown", "x"
    });
    expect(unknownFlag.type == CommandType::Invalid, "unknown flag must be invalid");
}

void testCliParseListUpdateDelete() {
    auto listCmd = Cli::parseArgs({"list"});
    expect(listCmd.type == CommandType::List, "list command parsed");

    auto updateCmd = Cli::parseArgs({
        "update", "--id", "1001", "--email", "ali.yilmaz@school.edu", "--department", "EE"
    });
    expect(updateCmd.type == CommandType::Update, "update command parsed");
    expect(updateCmd.id == 1001, "update id matches");
    expect(updateCmd.update.email.has_value() && *updateCmd.update.email == "ali.yilmaz@school.edu",
           "update email matches");
    expect(updateCmd.update.department.has_value() && *updateCmd.update.department == "EE",
           "update --department alias maps to department");

    auto emptyUpdate = Cli::parseArgs({"update", "--id", "1001"});
    expect(emptyUpdate.type == CommandType::Invalid, "update without fields must fail");

    auto deleteCmd = Cli::parseArgs({"delete", "--id", "1001"});
    expect(deleteCmd.type == CommandType::Delete && deleteCmd.id == 1001, "delete command parsed");
}

void testCliTableFormatting() {
    std::ostringstream emptyOut;
    Cli::printStudentsTable(emptyOut, {});
    expect(emptyOut.str().find("No students found") != std::string::npos,
           "empty list prints friendly message");

    std::ostringstream populatedOut;
    Cli::printStudentsTable(populatedOut, {
        {1001, "Ali", "Yilmaz", "CSE", "ali@school.edu"}
    });
    const std::string output = populatedOut.str();
    expect(output.find("1001") != std::string::npos, "table contains ID");
    expect(output.find("Ali") != std::string::npos, "table contains name");
    expect(output.find("Yilmaz") != std::string::npos, "table contains surname");
    expect(output.find("Total: 1 student(s)") != std::string::npos, "table contains total count");
}

void testLoggerWritesAndFilters() {
    const std::string tmpLog = "/tmp/sis_unit_test.log";
    std::remove(tmpLog.c_str());

    Logger::instance().configure(tmpLog, LogLevel::INFO);
    Logger::instance().debug("hidden-debug-message");
    Logger::instance().info("visible-info-message");
    Logger::instance().configure("", LogLevel::INFO); // close file handle

    std::ifstream in(tmpLog);
    expect(in.is_open(), "log file should be created");
    std::ostringstream buf;
    buf << in.rdbuf();
    const std::string content = buf.str();

    expect(content.find("hidden-debug-message") == std::string::npos,
           "DEBUG message should be filtered at INFO level");
    expect(content.find("visible-info-message") != std::string::npos,
           "INFO message should appear in log file");

    std::remove(tmpLog.c_str());
}

} // namespace

int main() {
    std::cout << "=== Running SIS Unit Tests ===\n";

    runTest("testValidatorValidPositiveId", testValidatorValidPositiveId);
    runTest("testValidatorRejectsInvalidIds", testValidatorRejectsInvalidIds);
    runTest("testValidatorEmailFormats", testValidatorEmailFormats);
    runTest("testValidatorNonEmptyAndTrim", testValidatorNonEmptyAndTrim);
    runTest("testValidatorFullStudent", testValidatorFullStudent);
    runTest("testCliParseAddValid", testCliParseAddValid);
    runTest("testCliParseAddInvalid", testCliParseAddInvalid);
    runTest("testCliParseListUpdateDelete", testCliParseListUpdateDelete);
    runTest("testCliTableFormatting", testCliTableFormatting);
    runTest("testLoggerWritesAndFilters", testLoggerWritesAndFilters);

    std::cout << "\nUnit Tests Summary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return (g_failed == 0) ? 0 : 1;
}
