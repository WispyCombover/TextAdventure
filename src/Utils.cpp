#include "Utils.h"
#include <random>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <sstream>

static std::mt19937& getRng() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    return gen;
}

long long rollRange(long long min, long long max) {
    if (min > max) {
        std::swap(min, max);
    }
    std::uniform_int_distribution<long long> dist(min, max);
    return dist(getRng());
}

long long convertToKB(long long amount, const std::string& unit) {
    std::string u = toLowerNorwegian(unit);
    if (u == "mb") return amount * 1024LL;
    if (u == "gb") return amount * 1024LL * 1024LL;
    if (u == "tb") return amount * 1024LL * 1024LL * 1024LL;
    return amount;  //Standard settes til kb for enkelthets skyld
}

std::string formatDataCurrency(long long kb) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    const long long MB = 1024LL;
    const long long GB = MB * 1024LL;
    const long long TB = GB * 1024LL;

    if (kb >= TB) {
        oss << (static_cast<double>(kb) / TB) << " TB";
    } else if (kb >= GB) {
        oss << (static_cast<double>(kb) / GB) << " GB";
    } else if (kb >= MB) {
        oss << (static_cast<double>(kb) / MB) << " MB";
    } else {
        return std::to_string(kb) + " kB";
    }
    return oss.str();
}

int rollDice(int sides) {
    if (sides <= 0) return 0;
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, sides);
    return dis(gen);
}

namespace {
    //Teller synlige UTF-8 tegn
    size_t utf8Length(const std::string& s) {
        size_t len = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) {
                ++len;
            }
        }
        return len;
    }
}

std::string wordWrap(const std::string& text, size_t width, const std::string& indent) {
    if (width == 0) return text;

    std::istringstream paragraphs(text);
    std::string paragraph;
    std::string result;
    bool firstParagraph = true;

    //Bevarer eksisterende linjeskift
    while (std::getline(paragraphs, paragraph)) {
        if (!firstParagraph) {
            result += "\n";
        }
        firstParagraph = false;

        if (paragraph.empty()) {
            continue;
        }

        std::istringstream words(paragraph);
        std::string word;
        std::string currentLine = indent;
        size_t currentLen = utf8Length(indent);
        bool firstWordOnLine = true;

        while (words >> word) {
            size_t wordLen = utf8Length(word);

            if (firstWordOnLine) {
                currentLine += word;
                currentLen += wordLen;
                firstWordOnLine = false;
            } else if (currentLen + 1 + wordLen <= width) {
                currentLine += " " + word;
                currentLen += 1 + wordLen;
            } else {
                result += currentLine + "\n";
                currentLine = indent + word;
                currentLen = utf8Length(indent) + wordLen;
            }
        }
        result += currentLine;
    }
    //Dersom originaltekst slutter med '\n' - behold det
    if (!text.empty() && text.back() == '\n') {
        result += "\n";
    }
    return result;
}

void printWrapped(const std::string& text, size_t width, const std::string& indent) {
    std::cout << wordWrap(text, width, indent) << "\n";
}