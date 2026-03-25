/**
 * logger.cpp — Logger implementations
 *
 * Cross-TU edges:
 *   main.cpp → ConsoleLogger::instance().log() → ConsoleLogger::write()
 *   main.cpp → log_and_process<ConsoleLogger>() (template instantiated in main.cpp)
 *   main.cpp → filtered_log() → filter() (function pointer from another TU)
 *   logger.h (CRTP template) → Derived::write() (static dispatch resolved per TU)
 */

#include "logger.h"

// ── ConsoleLogger ───────────────────────────────────────────────────────────

void ConsoleLogger::write(const std::string& msg) {
    std::cout << "[ConsoleLogger] " << msg << "\n";
}

ConsoleLogger& ConsoleLogger::instance() {
    static ConsoleLogger logger;
    return logger;
}

// ── FileLogger ──────────────────────────────────────────────────────────────

FileLogger::FileLogger(const std::string& filename) : filename_(filename) {
    std::cout << "[FileLogger::FileLogger] file=" << filename << "\n";
}

void FileLogger::write(const std::string& msg) {
    // Simulated file write
    std::cout << "[FileLogger → " << filename_ << "] " << msg << "\n";
}

// ── Log filter functions ────────────────────────────────────────────────────

bool accept_all(const std::string& /*msg*/) {
    return true;
}

bool reject_debug(const std::string& msg) {
    // Reject messages starting with "DEBUG"
    return msg.substr(0, 5) != "DEBUG";
}

void filtered_log(ConsoleLogger& logger, LogFilter filter, const std::string& msg) {
    std::cout << "[filtered_log]\n";
    if (filter(msg)) {           // indirect call — target depends on caller
        logger.log(msg);         // CRTP: log() → ConsoleLogger::write()
    } else {
        std::cout << "[filtered_log] message rejected\n";
    }
}
