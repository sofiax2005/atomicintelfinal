#ifndef UTILITIES_H
#define UTILITIES_H

#include <chrono>
#include <sstream>
#include <iomanip>
#include <iostream>

// --- Colors ---
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define GRAY    "\033[90m"

// --- Timestamp helper ---
inline std::string getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::tm* local = std::localtime(&timeT);
    std::ostringstream oss;
    oss << std::put_time(local, "%H:%M:%S");
    return oss.str();
}

// --- Unified pretty logger ---
inline void logInfo(const std::string& msg) {
    std::cout << CYAN << "[" << getTimestamp() << "] [INFO] " << RESET << msg << std::endl;
}

inline void logSuccess(const std::string& msg) {
    std::cout << GREEN << "[" << getTimestamp() << "] [OK]   " << RESET << msg << std::endl;
}

inline void logWarn(const std::string& msg) {
    std::cout << YELLOW << "[" << getTimestamp() << "] [WARN] " << RESET << msg << std::endl;
}

inline void logError(const std::string& msg) {
    std::cerr << RED << "[" << getTimestamp() << "] [ERR]  " << RESET << msg << std::endl;
}

#endif
