#include "logger.h"

void Logger::success(const std::string &message) {
    std::cout << AnsiConstructor()
        .foregroundColor(AnsiColor::GREEN)
        .bold()
        .text("[SUCCESS]: ")
        .unbold()
        .text(message)
        .reset()
        .str() << std::endl;
}
void Logger::info(const std::string &message) {
    std::cout << AnsiConstructor()
        .foregroundColor(AnsiColor::BLUE)
        .bold()
        .text("[INFO]: ")
        .unbold()
        .text(message)
        .reset()
        .str() << std::endl;
}
void Logger::warn(const std::string &message) {
    std::cout << AnsiConstructor()
        .foregroundColor(AnsiColor::YELLOW)
        .bold()
        .text("[WARNING]: ")
        .unbold()
        .text(message)
        .reset()
        .str() << std::endl;
}
void Logger::error(const std::string &message) {
    std::cout << AnsiConstructor()
        .foregroundColor(AnsiColor::RED)
        .bold()
        .text("[ERROR]: ")
        .unbold()
        .text(message)
        .reset()
        .str() << std::endl;
}
void Logger::debug(const std::string &message) {
    std::cout << AnsiConstructor()
        .foregroundColor(AnsiColor::MAGENTA)
        .bold()
        .text("[DEBUG]: ")
        .unbold()
        .text(message)
        .reset()
        .str() << std::endl;
}

AnsiConstructor::AnsiConstructor() {
    AnsiConstructor::output = "\033[";
}
AnsiConstructor::AnsiConstructor(std::string prefix){
    AnsiConstructor::output = prefix;
}
AnsiConstructor AnsiConstructor::reset() {
    AnsiConstructor::output += "\033[0m";
    return *this;
}
AnsiConstructor AnsiConstructor::foregroundColor(AnsiColor color) {
    AnsiConstructor::output += std::to_string(static_cast<int>(color) + 30) + "m";
    return *this;
}
AnsiConstructor AnsiConstructor::backgroundColor(AnsiColor color) {
    AnsiConstructor::output += std::to_string(static_cast<int>(color) + 40) + "m";
    return *this;
}
AnsiConstructor AnsiConstructor::foregroundColor(int r, int g, int b) {
    AnsiConstructor::output += "38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
    return *this;
}
AnsiConstructor AnsiConstructor::backgroundColor(int r, int g, int b) {
    AnsiConstructor::output += "48;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
    return *this;
}
AnsiConstructor AnsiConstructor::bold() {
    AnsiConstructor::output += "\033[1m";
    return *this;
}
AnsiConstructor AnsiConstructor::underline() {
    AnsiConstructor::output += "\033[4m";
    return *this;
}
AnsiConstructor AnsiConstructor::italic() {
    AnsiConstructor::output += "\033[3m";
    return *this;
}
AnsiConstructor AnsiConstructor::unbold() {
    AnsiConstructor::output += "\033[22m";
    return *this;
}
AnsiConstructor AnsiConstructor::removeUnderline() {
    AnsiConstructor::output += "\033[24m";
    return *this;
}
AnsiConstructor AnsiConstructor::unitalicize() {
    AnsiConstructor::output += "\033[23m";
    return *this;
}
AnsiConstructor AnsiConstructor::text(std::string text) {
    AnsiConstructor::output += text;
    return *this;
}
std::string AnsiConstructor::str() {
    return AnsiConstructor::output;
}

