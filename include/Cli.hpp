#pragma once

#include "Student.hpp"
#include "StudentRepository.hpp"

#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace sis {

enum class CommandType {
    Help,
    Version,
    Add,
    List,
    Update,
    Delete,
    Invalid
};

struct ParsedCommand {
    CommandType type = CommandType::Invalid;
    int id = 0;
    Student student;
    StudentUpdate update;
    std::string error;
};

class Cli {
public:
    static ParsedCommand parseArgs(const std::vector<std::string>& args);
    static void printUsage(std::ostream& out);
    static void printStudentsTable(std::ostream& out, const std::vector<Student>& students);
};

} // namespace sis
