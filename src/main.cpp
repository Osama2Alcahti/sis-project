#include "Cli.hpp"
#include "Database.hpp"
#include "Logger.hpp"
#include "StudentRepository.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    using namespace sis;

    Logger::instance().configureFromEnv();

    std::vector<std::string> args;
    args.reserve(argc > 1 ? static_cast<std::size_t>(argc - 1) : 0);
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    ParsedCommand cmd = Cli::parseArgs(args);

    if (cmd.type == CommandType::Help) {
        Cli::printUsage(std::cout);
        return 0;
    }

    if (cmd.type == CommandType::Version) {
        std::cout << "sis v1.0.0\n";
        return 0;
    }

    if (cmd.type == CommandType::Invalid) {
        Logger::instance().warn("Invalid CLI arguments: " + cmd.error);
        std::cerr << "Error: " << cmd.error << "\n\n";
        Cli::printUsage(std::cerr);
        return 2;
    }

    try {
        DbConfig cfg = Database::loadConfigFromEnv();
        Database db(cfg);
        db.ensureSchema();
        StudentRepository repo(db);

        switch (cmd.type) {
            case CommandType::Add: {
                repo.addStudent(cmd.student);
                std::cout << "Student added successfully: ID=" << cmd.student.id
                          << " (" << cmd.student.name << " " << cmd.student.surname << ")\n";
                return 0;
            }
            case CommandType::List: {
                auto students = repo.listStudents();
                Cli::printStudentsTable(std::cout, students);
                return 0;
            }
            case CommandType::Update: {
                Student updated = repo.updateStudent(cmd.id, cmd.update);
                std::cout << "Student updated successfully: ID=" << updated.id
                          << " (" << updated.name << " " << updated.surname
                          << ", " << updated.department << ", " << updated.email << ")\n";
                return 0;
            }
            case CommandType::Delete: {
                repo.deleteStudent(cmd.id);
                std::cout << "Student deleted successfully: ID=" << cmd.id << "\n";
                return 0;
            }
            default:
                return 2;
        }
    } catch (const ValidationError& ex) {
        std::cerr << "Validation Error: " << ex.what() << "\n";
        return 2;
    } catch (const DuplicateStudentError& ex) {
        std::cerr << "Conflict Error: " << ex.what() << "\n";
        return 3;
    } catch (const StudentNotFoundError& ex) {
        std::cerr << "Not Found Error: " << ex.what() << "\n";
        return 4;
    } catch (const std::exception& ex) {
        Logger::instance().error(std::string("Unhandled error: ") + ex.what());
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
