#pragma once
#include <string>
#include <vector>

namespace term {
    
    enum class Color {
        Default,
        Cyan,
        Green,
        Yellow,
        Red,
        Magenta,
        Gray
    };

    char pollKey();

    void overwriteTail(int lineCount, const std::string& text);

    void init();
    void shutdown();

    void print(const std::string& text);
    void println(const std::string& text = "");
    void clear();

    bool readLine(std::string& outLine);

    void setQuickActions(const std::vector<std::string>& actions);

    int runMainLoop(int (*gameEntry)(int, char**), int argc, char** argv);
}