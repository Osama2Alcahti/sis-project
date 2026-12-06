#include "Cli.hpp"
#include "Validator.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <unordered_map>

namespace sis {

namespace {

bool parseFlags(const std::vector<std::string>& args,
                std::size_t startIdx,
                std::unordered_map<std::string, std::string>& flags,
                std::string& error) {
    for (std::size_t i = startIdx; i < args.size(); ++i) {
        const std::string& key = args[i];
        if (key.rfind("--", 0) != 0) {
            error = "Unexpected positional argument: '" + key + "'.";
            return false;
        }
        if (i + 1 >= args.size()) {
            error = "Missing value for option '" + key + "'.";
            return false;
        }
        const std::string& val = args[++i];
        if (key == "--department") {
            flags["--dept"] = val;
        } else {
            flags[key] = val;
        }
    }
    return true;
}

bool ensureAllowedFlags(const std::unordered_map<std::string, std::string>& flags,
                        const std::vector<std::string>& allowed,
                        std::string& error) {
    for (const auto& [k, _] : flags) {
        if (std::find(allowed.begin(), allowed.end(), k) == allowed.end()) {
            error = "Unknown option: '" + k + "'.";
            return false;
        }
    }
    return true;
}

} // namespace

ParsedCommand Cli::parseArgs(const std::vector<std::string>& args) {
    ParsedCommand cmd;
    if (args.empty()) {
        cmd.type = CommandType::Help;
        return cmd;
    }

    const std::string& subcmd = args[0];

    if (subcmd == "-h" || subcmd == "--help" || subcmd == "help") {
        cmd.type = CommandType::Help;
        return cmd;
    }
    if (subcmd == "-v" || subcmd == "--version" || subcmd == "version") {
        cmd.type = CommandType::Version;
        return cmd;
    }

    if (subcmd == "list") {
        if (args.size() > 1) {
            cmd.type = CommandType::Invalid;
            cmd.error = "'list' does not accept extra arguments.";
            return cmd;
        }
        cmd.type = CommandType::List;
        return cmd;
    }

    std::unordered_map<std::string, std::string> flags;
    if (!parseFlags(args, 1, flags, cmd.error)) {
        cmd.type = CommandType::Invalid;
        return cmd;
    }

    if (subcmd == "add") {
        if (!ensureAllowedFlags(flags, {"--id", "--name", "--surname", "--dept", "--email"}, cmd.error)) {
            cmd.type = CommandType::Invalid;
            return cmd;
        }
        for (const char* req : {"--id", "--name", "--surname", "--dept", "--email"}) {
            if (flags.find(req) == flags.end()) {
                cmd.type = CommandType::Invalid;
                cmd.error = std::string("Missing required option '") + req + "' for 'add'.";
                return cmd;
            }
        }

        int parsedId = 0;
        auto idCheck = Validator::parsePositiveId(flags["--id"], parsedId);
        if (!idCheck.valid) {
            cmd.type = CommandType::Invalid;
            cmd.error = idCheck.error;
            return cmd;
        }

        cmd.student.id = parsedId;
        cmd.student.name = Validator::trim(flags["--name"]);
        cmd.student.surname = Validator::trim(flags["--surname"]);
        cmd.student.department = Validator::trim(flags["--dept"]);
        cmd.student.email = Validator::trim(flags["--email"]);

        auto studentCheck = Validator::validateStudent(cmd.student);
        if (!studentCheck.valid) {
            cmd.type = CommandType::Invalid;
            cmd.error = studentCheck.error;
            return cmd;
        }

        cmd.id = parsedId;
        cmd.type = CommandType::Add;
        return cmd;
    }

    if (subcmd == "update") {
        if (!ensureAllowedFlags(flags, {"--id", "--name", "--surname", "--dept", "--email"}, cmd.error)) {
            cmd.type = CommandType::Invalid;
            return cmd;
        }
        if (flags.find("--id") == flags.end()) {
            cmd.type = CommandType::Invalid;
            cmd.error = "Missing required option '--id' for 'update'.";
            return cmd;
        }

        int parsedId = 0;
        auto idCheck = Validator::parsePositiveId(flags["--id"], parsedId);
        if (!idCheck.valid) {
            cmd.type = CommandType::Invalid;
            cmd.error = idCheck.error;
            return cmd;
        }

        if (flags.count("--name")) {
            auto res = Validator::validateNonEmptyField("name", flags["--name"]);
            if (!res.valid) { cmd.type = CommandType::Invalid; cmd.error = res.error; return cmd; }
            cmd.update.name = Validator::trim(flags["--name"]);
        }
        if (flags.count("--surname")) {
            auto res = Validator::validateNonEmptyField("surname", flags["--surname"]);
            if (!res.valid) { cmd.type = CommandType::Invalid; cmd.error = res.error; return cmd; }
            cmd.update.surname = Validator::trim(flags["--surname"]);
        }
        if (flags.count("--dept")) {
            auto res = Validator::validateNonEmptyField("department", flags["--dept"]);
            if (!res.valid) { cmd.type = CommandType::Invalid; cmd.error = res.error; return cmd; }
            cmd.update.department = Validator::trim(flags["--dept"]);
        }
        if (flags.count("--email")) {
            auto res = Validator::validateEmail(flags["--email"]);
            if (!res.valid) { cmd.type = CommandType::Invalid; cmd.error = res.error; return cmd; }
            cmd.update.email = Validator::trim(flags["--email"]);
        }

        if (!cmd.update.hasAnyField()) {
            cmd.type = CommandType::Invalid;
            cmd.error = "Provide at least one field to update (--name, --surname, --dept, --email).";
            return cmd;
        }

        cmd.id = parsedId;
        cmd.type = CommandType::Update;
        return cmd;
    }

    if (subcmd == "delete") {
        if (!ensureAllowedFlags(flags, {"--id"}, cmd.error)) {
            cmd.type = CommandType::Invalid;
            return cmd;
        }
        if (flags.find("--id") == flags.end()) {
            cmd.type = CommandType::Invalid;
            cmd.error = "Missing required option '--id' for 'delete'.";
            return cmd;
        }

        int parsedId = 0;
        auto idCheck = Validator::parsePositiveId(flags["--id"], parsedId);
        if (!idCheck.valid) {
            cmd.type = CommandType::Invalid;
            cmd.error = idCheck.error;
            return cmd;
        }

        cmd.id = parsedId;
        cmd.type = CommandType::Delete;
        return cmd;
    }

    cmd.type = CommandType::Invalid;
    cmd.error = "Unknown command: '" + subcmd + "'. Run './sis --help' for usage.";
    return cmd;
}

void Cli::printUsage(std::ostream& out) {
    out << "Student Information System (SIS) v1.0\n\n"
        << "Usage:\n"
        << "  sis add    --id <ID> --name <NAME> --surname <SURNAME> --dept <DEPT> --email <EMAIL>\n"
        << "  sis list\n"
        << "  sis update --id <ID> [--name <NAME>] [--surname <SURNAME>] [--dept <DEPT>] [--email <EMAIL>]\n"
        << "  sis delete --id <ID>\n"
        << "  sis --help | --version\n";
}

void Cli::printStudentsTable(std::ostream& out, const std::vector<Student>& students) {
    if (students.empty()) {
        out << "No students found.\n";
        return;
    }

    std::size_t wId = 4;
    std::size_t wName = 4;
    std::size_t wSurname = 7;
    std::size_t wDept = 10;
    std::size_t wEmail = 5;

    for (const auto& s : students) {
        wId = std::max(wId, std::to_string(s.id).size());
        wName = std::max(wName, s.name.size());
        wSurname = std::max(wSurname, s.surname.size());
        wDept = std::max(wDept, s.department.size());
        wEmail = std::max(wEmail, s.email.size());
    }

    auto printSeparator = [&]() {
        out << '+' << std::string(wId + 2, '-')
            << '+' << std::string(wName + 2, '-')
            << '+' << std::string(wSurname + 2, '-')
            << '+' << std::string(wDept + 2, '-')
            << '+' << std::string(wEmail + 2, '-') << "+\n";
    };

    printSeparator();
    out << "| " << std::left << std::setw(static_cast<int>(wId)) << "ID"
        << " | " << std::setw(static_cast<int>(wName)) << "NAME"
        << " | " << std::setw(static_cast<int>(wSurname)) << "SURNAME"
        << " | " << std::setw(static_cast<int>(wDept)) << "DEPARTMENT"
        << " | " << std::setw(static_cast<int>(wEmail)) << "EMAIL" << " |\n";
    printSeparator();

    for (const auto& s : students) {
        out << "| " << std::left << std::setw(static_cast<int>(wId)) << s.id
            << " | " << std::setw(static_cast<int>(wName)) << s.name
            << " | " << std::setw(static_cast<int>(wSurname)) << s.surname
            << " | " << std::setw(static_cast<int>(wDept)) << s.department
            << " | " << std::setw(static_cast<int>(wEmail)) << s.email << " |\n";
    }
    printSeparator();
    out << "Total: " << students.size() << " student(s)\n";
}

} // namespace sis
