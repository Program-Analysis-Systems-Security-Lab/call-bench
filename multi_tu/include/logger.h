#ifndef LOGGER_H
#define LOGGER_H

#include <iostream>
#include <string>
#include <functional>

/**
 * Cross-TU test: CRTP, templates, and static methods across TU boundaries.
 * Template defined in header (must be), but instantiated in different TUs.
 */

// ── CRTP Logger base — template in header, instantiated per-TU ──────────────
template <typename Derived>
class LoggerBase {
public:
    void log(const std::string& msg) {
        // Static dispatch to derived — tree-sitter must resolve per instantiation
        static_cast<Derived*>(this)->write(msg);
    }

    void log_with_prefix(const std::string& prefix, const std::string& msg) {
        log(prefix + ": " + msg);  // calls log() which calls Derived::write()
    }
};

// ── Concrete loggers — declared here, defined in logger.cpp ─────────────────
class ConsoleLogger : public LoggerBase<ConsoleLogger> {
public:
    void write(const std::string& msg);
    static ConsoleLogger& instance();  // singleton — defined in logger.cpp
};

class FileLogger : public LoggerBase<FileLogger> {
    std::string filename_;
public:
    explicit FileLogger(const std::string& filename);
    void write(const std::string& msg);
};

// ── Generic processing template — header-only ──────────────────────────────
template <typename Logger>
void log_and_process(Logger& logger, const std::string& data) {
    logger.log("processing: " + data);
    // Simulated processing
    logger.log("done: " + data);
}

// ── Function pointer callback for log filtering — defined in logger.cpp ─────
using LogFilter = bool (*)(const std::string& msg);

bool accept_all(const std::string& msg);
bool reject_debug(const std::string& msg);

void filtered_log(ConsoleLogger& logger, LogFilter filter, const std::string& msg);

#endif // LOGGER_H
