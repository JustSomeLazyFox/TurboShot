#pragma once

#include <string>
#include <iostream>

class Logger {
    public:
    static void success(const std::string &message);
    static void info(const std::string &message);
    static void warn(const std::string &message);
    static void error(const std::string &message);
    static void debug(const std::string &message);
    static void assertCondition(bool condition, const std::string &successMessage, const std::string &failMessage) {
        if (!condition) {
            error(failMessage);
            return;
        }
        success(successMessage);
    }
};

enum class AnsiColor {
    BLACK,
    RED,
    GREEN,
    YELLOW,
    BLUE,
    MAGENTA,
    CYAN,
    WHITE,
    DEFAULT
};

class AnsiConstructor {
    private:
        std::string output;
    public:
        AnsiConstructor();
        AnsiConstructor(std::string prefix);

        AnsiConstructor reset();
        AnsiConstructor foregroundColor(AnsiColor color);
        AnsiConstructor backgroundColor(AnsiColor color);
        AnsiConstructor foregroundColor(int r, int g, int b);
        AnsiConstructor backgroundColor(int r, int g, int b);
        AnsiConstructor bold();
        AnsiConstructor underline();
        AnsiConstructor italic();
        AnsiConstructor unbold();
        AnsiConstructor removeUnderline();
        AnsiConstructor unitalicize();
        AnsiConstructor text(std::string text);

        std::string str();
};
