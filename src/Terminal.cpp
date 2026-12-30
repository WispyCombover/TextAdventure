#include <iostream>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <thread>
#include <atomic>
#include <algorithm>
#include <streambuf>
#include <cmath>
#include <cstring>

#include "Terminal.h"
#include "SteamIntegration.h"
#include "GameSettings.h"
#include "Localization.h"




#ifdef USE_RAYLIB_GUI
#include "raylib.h"
    Sound createRetroTone(float startFreq, float endFreq, float durationSec, float volume, bool squareWave) {
    const int sampleRate = 44100;
    const int sampleCount = static_cast<int>(sampleRate * durationSec);
    short* samples = static_cast<short*>(RL_MALLOC(sampleCount * sizeof(short)));

    float phase = 0.0f;
    for (int i = 0; i < sampleCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(sampleCount);
        float freq = startFreq + (endFreq - startFreq) * t;
        float env = (1.0f - t) * (1.0f - t); // Smooth exponential decay

        phase += (2.0f * 3.14159265f * freq) / static_cast<float>(sampleRate);
        float raw = squareWave ? (std::sin(phase) >= 0.0f ? 1.0f : -1.0f) : std::sin(phase);
        samples[i] = static_cast<short>(raw * env * volume * 32767.0f);
    }

    Wave wave = { 0 };
    wave.frameCount = static_cast<unsigned int>(sampleCount);
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound snd = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return snd;
}

Sound createPowTone(float durationSec, float volume) {
    const int sampleRate = 44100;
    const int sampleCount = static_cast<int>(sampleRate * durationSec);
    short* samples = static_cast<short*>(RL_MALLOC(sampleCount * sizeof(short)));

    float phase = 0.0f;
    uint32_t noiseState = 0x1337BEEF; // Fast deterministic LFSR/LCG for retro white noise

    for (int i = 0; i < sampleCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(sampleCount);

        // 1. Rapid downward pitch sweep (320 Hz -> 42 Hz) for the heavy punch
        float freq = 42.0f + 278.0f * std::pow(1.0f - t, 3.0f);
        phase += (2.0f * 3.14159265f * freq) / static_cast<float>(sampleRate);
        float punch = std::sin(phase) * std::pow(1.0f - t, 1.5f);

        // 2. Crisp white noise burst that decays quickly for the "POW!" snap
        noiseState = noiseState * 1664525u + 1013904223u;
        float noise = (static_cast<float>((noiseState >> 16) & 0xFFFF) / 32767.5f) - 1.0f;
        float noiseEnv = std::pow(1.0f - t, 4.0f);

        // Mix 60% punch + 40% noise burst, with a touch of soft clipping for retro grit
        float mixed = std::clamp((punch * 0.65f + noise * noiseEnv * 0.55f) * 1.4f, -1.0f, 1.0f);
        samples[i] = static_cast<short>(mixed * volume * 32767.0f);
    }

    Wave wave = { 0 };
    wave.frameCount = static_cast<unsigned int>(sampleCount);
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound snd = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return snd;
}

#define TSF_IMPLEMENTATION
#include "tsf.h"
#define TML_IMPLEMENTATION
#include "tml.h"

#endif

namespace {

struct TextSpan {
    std::string text;
    term::Color color = term::Color::Default;
    bool bold = false;
    bool strikethrough = false;
};

struct TerminalLine {
    std::vector<TextSpan> spans;
};

std::mutex g_ioMutex;
std::condition_variable g_inputCv;
std::queue<std::string> g_inputQueue;
std::queue<char> g_rawKeyQueue;
std::vector<TerminalLine> g_lines(1);
std::vector<std::string> g_quickActions = { "se", "sekk", "status", "hjelp" };
term::MouseEvent g_mouseState;
#ifdef USE_RAYLIB_GUI
    Rectangle g_hoverRect = { 0, 0, 0, 0 };
#endif
bool g_hoverRectActive = false;
term::HudState g_hudState;
std::atomic<bool> g_appRunning{true};
std::atomic<bool> g_scrollToBottom{true};
std::atomic<bool> g_fullscreenMode{true};
std::atomic<bool> g_waitingForLine{false};
std::atomic<bool> g_ignoreNextEnter{false};

std::atomic<int> g_pendingSoundMask{0};
std::atomic<float> g_shakeIntensity{0.0f};
std::atomic<float> g_shakeDuration{0.0f};
std::atomic<float> g_glitchIntensity{0.0f};
std::atomic<float> g_glitchDuration{0.0f};

std::atomic<int> g_pendingFlashColor{0};
std::atomic<float> g_pendingFlashDuration{0.0f};

std::atomic<float> g_powerOffDuration{0.0f};

std::atomic<bool> g_splashMusicPlaying{false};

std::atomic<bool> g_imageSplashActive{false};
std::string g_splashImagePath;
std::string g_splashCaption;
std::string g_splashPrompt;


term::Color g_currentColor = term::Color::Default;
bool g_currentBold = false;
bool g_currentStrike = false;

std::string normalizeToUtf8(const std::string& input) {
    std::string s = input;

    for (int pass = 0; pass < 2; ++pass) {
        std::string next;
        next.reserve(s.size());
        bool changed = false;

        for (size_t i = 0; i < s.size(); ++i) {
            unsigned char c0 = static_cast<unsigned char>(s[i]);
            if (c0 == 0xC3 && i + 3 < s.size()) {
                unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
                unsigned char c2 = static_cast<unsigned char>(s[i + 2]);
                unsigned char c3 = static_cast<unsigned char>(s[i + 3]);
                if ((c1 == 0x82 || c1 == 0x83) && c2 == 0xC2 && (c3 >= 0x80 && c3 <= 0xBF)) {
                    unsigned char origLead = (c1 == 0x83) ? 0xC3 : 0xC2;
                    next.push_back(static_cast<char>(origLead));
                    next.push_back(static_cast<char>(c3));
                    i += 3;
                    changed = true;
                    continue;
                }
                if ((c1 == 0x82 || c1 == 0x83) && (c2 >= 0x80 && c2 <= 0xBF)) {
                    unsigned char origLead = (c1 == 0x83) ? 0xC3 : 0xC2;
                    next.push_back(static_cast<char>(origLead));
                    next.push_back(static_cast<char>(c2));
                    i += 2;
                    changed = true;
                    continue;
                }
            }
            next.push_back(static_cast<char>(c0));
        }

        s = std::move(next);
        if (!changed) break;
    }

    std::string out;
    out.reserve(s.size() + 8);
    const size_t n = s.size();
    for (size_t i = 0; i < n; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else if ((c & 0xE0) == 0xC0 && i + 1 < n && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            out.push_back(static_cast<char>(c));
            out.push_back(s[++i]);
        } else if ((c & 0xF0) == 0xE0 && i + 2 < n &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80 &&
                   (static_cast<unsigned char>(s[i + 2]) & 0xC0) == 0x80) {
            out.push_back(static_cast<char>(c));
            out.push_back(s[++i]);
            out.push_back(s[++i]);
        } else if ((c & 0xF8) == 0xF0 && i + 3 < n &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80 &&
                   (static_cast<unsigned char>(s[i + 2]) & 0xC0) == 0x80 &&
                   (static_cast<unsigned char>(s[i + 3]) & 0xC0) == 0x80) {
            out.push_back(static_cast<char>(c));
            out.push_back(s[++i]);
            out.push_back(s[++i]);
            out.push_back(s[++i]);
        } else {
            uint32_t cp = c;
            switch (c) {
                case 0x80: cp = 0x20AC; break;
                case 0x91: cp = 0x2018; break;
                case 0x92: cp = 0x2019; break;
                case 0x93: cp = 0x201C; break;
                case 0x94: cp = 0x201D; break;
                case 0x96: cp = 0x2013; break;
                case 0x97: cp = 0x2014; break;
                default:   cp = c;      break;
            }
            if (cp < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }
    }
    return out;
}

void pushRawKey(char k) {
    std::lock_guard<std::mutex> lock(g_ioMutex);
    if (g_rawKeyQueue.size() < 32) {
        g_rawKeyQueue.push(k);
    }
}

void applyAnsiCode(const std::string& code) {
    if (code == "0" || code.empty()) {
        g_currentColor = term::Color::Default;
        g_currentBold = false;
        g_currentStrike = false;
    } else if (code == "1") {
        g_currentBold = true;
    } else if (code == "9") {
        g_currentStrike = true;
    } else if (code == "31" || code == "91") {
        g_currentColor = term::Color::Red;
    } else if (code == "32" || code == "92") {
        g_currentColor = term::Color::Green;
    } else if (code == "33" || code == "93") {
        g_currentColor = term::Color::Yellow;
    } else if (code == "35" || code == "95") {
        g_currentColor = term::Color::Magenta;
    } else if (code == "36" || code == "96") {
        g_currentColor = term::Color::Cyan;
    } else if (code == "90" || code == "37") {
        g_currentColor = term::Color::Gray;
    }
}

void appendToBuffer(const std::string& rawInput) {
    std::lock_guard<std::mutex> lock(g_ioMutex);

    auto appendNormalizedText = [&](const std::string& textPart) {
        if (textPart.empty()) return;
        auto& spans = g_lines.back().spans;
        if (!spans.empty() &&
            spans.back().color == g_currentColor &&
            spans.back().bold == g_currentBold &&
            spans.back().strikethrough == g_currentStrike) {
            spans.back().text = normalizeToUtf8(spans.back().text + textPart);
        } else {
            spans.push_back({ normalizeToUtf8(textPart), g_currentColor, g_currentBold, g_currentStrike });
        }
    };

    std::string chunk;
    for (size_t i = 0; i < rawInput.size(); ++i) {
        if (rawInput[i] == '\033' && i + 1 < rawInput.size() && rawInput[i + 1] == '[') {
            appendNormalizedText(chunk);
            chunk.clear();

            if (rawInput.compare(i + 2, 2, "2J") == 0 || rawInput.compare(i + 2, 2, "3J") == 0) {
                g_lines.clear();
                g_lines.emplace_back();
                g_scrollToBottom = true;
                i += 3;
                continue;
            }
            if (rawInput[i + 2] == 'H') {
                i += 2;
                continue;
            }

            size_t end = rawInput.find('m', i + 2);
            if (end != std::string::npos) {
                applyAnsiCode(rawInput.substr(i + 2, end - (i + 2)));
                i = end;
                continue;
            }
        }
        if (rawInput[i] == '\n') {
            appendNormalizedText(chunk);
            chunk.clear();
            g_lines.emplace_back();
            if (g_lines.size() > 1500) {
                g_lines.erase(g_lines.begin());
            }
        } else {
            chunk += rawInput[i];
        }
    }
    appendNormalizedText(chunk);
    g_scrollToBottom = true;
}

#ifdef USE_RAYLIB_GUI
::Color toRaylibColor(term::Color c) {
    switch (c) {
        case term::Color::Cyan:    return { 80, 220, 235, 255 };
        case term::Color::Green:   return { 95, 230, 125, 255 };
        case term::Color::Yellow:  return { 245, 210, 85, 255 };
        case term::Color::Red:     return { 245, 85, 85, 255 };
        case term::Color::Magenta: return { 215, 130, 245, 255 };
        case term::Color::Gray:    return { 145, 158, 170, 255 };
        default:                   return { 230, 236, 242, 255 };
    }
}

class TermStreamBuf : public std::streambuf {
protected:
    int overflow(int c) override {
        if (c != EOF) {
            char ch = static_cast<char>(c);
            appendToBuffer(std::string(1, ch));
        }
        return c;
    }

    std::streamsize xsputn(const char* s, std::streamsize count) override {
        if (s && count > 0) {
            appendToBuffer(std::string(s, static_cast<size_t>(count)));
        }
        return count;
    }
};

TermStreamBuf g_termBuf;
std::streambuf* g_origCoutBuf = nullptr;

Font loadBestMonospaceFont(int fontSize) {
    std::vector<int> codepoints;
    for (int cp = 32; cp <= 255; ++cp) codepoints.push_back(cp);
    for (int cp = 0x2500; cp <= 0x259F; ++cp) codepoints.push_back(cp);
    codepoints.push_back(0x25CF);
    codepoints.push_back(0x2190);
    codepoints.push_back(0x2191);
    codepoints.push_back(0x2192);
    codepoints.push_back(0x2193);

    const char* candidates[] = {
        "assets/JetBrainsMono-Regular.ttf",
        "../assets/JetBrainsMono-Regular.ttf",
        "../../assets/JetBrainsMono-Regular.ttf",
#ifdef _WIN32
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/lucon.ttf",
        "C:/Windows/Fonts/cour.ttf",
#elif defined(__APPLE__)
        "/System/Library/Fonts/Menlo.ttc",
        "/System/Library/Fonts/Monaco.ttf",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
#endif
    };

    for (const char* path : candidates) {
        if (FileExists(path)) {
            Font f = LoadFontEx(path, fontSize * 2, codepoints.data(), static_cast<int>(codepoints.size()));
            if (f.texture.id != 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_POINT);
                return f;
            }
        }
    }

    return GetFontDefault();
}

std::vector<TerminalLine> buildWrappedLines(
    const std::vector<TerminalLine>& rawLines,
    Font font,
    float fontSize,
    float maxWidthPx)
{
    std::vector<TerminalLine> wrapped;
    wrapped.reserve(rawLines.size() + 32);

    for (const auto& line : rawLines) {
        if (line.spans.empty()) {
            wrapped.emplace_back();
            continue;
        }

        TerminalLine curLine;
        float curWidthPx = 0.0f;

        for (const auto& span : line.spans) {
            size_t pos = 0;
            const std::string& txt = span.text;

            while (pos < txt.size()) {
                size_t byteIdx = pos;
                size_t lastSpaceByte = std::string::npos;
                size_t fitEndByte = pos;

                while (byteIdx < txt.size()) {
                    if (txt[byteIdx] == ' ') lastSpaceByte = byteIdx;
                    unsigned char uc = static_cast<unsigned char>(txt[byteIdx]);
                    size_t seqLen = (uc < 0x80) ? 1 : ((uc & 0xE0) == 0xC0) ? 2 : ((uc & 0xF0) == 0xE0) ? 3 : 4;
                    size_t nextByte = std::min(txt.size(), byteIdx + seqLen);

                    std::string candidate = txt.substr(pos, nextByte - pos);
                    float candWidth = MeasureTextEx(font, candidate.c_str(), fontSize, 1.0f).x;

                    if (curWidthPx + candWidth > maxWidthPx && (curWidthPx > 0.0f || fitEndByte > pos)) {
                        break;
                    }
                    fitEndByte = nextByte;
                    byteIdx = nextByte;
                }

                if (byteIdx < txt.size() && lastSpaceByte != std::string::npos && lastSpaceByte > pos) {
                    std::string part = txt.substr(pos, lastSpaceByte - pos);
                    if (!part.empty()) {
                        curLine.spans.push_back({ part, span.color, span.bold, span.strikethrough });
                    }
                    wrapped.push_back(std::move(curLine));
                    curLine = TerminalLine{};
                    curWidthPx = 0.0f;
                    pos = lastSpaceByte + 1;
                } else {
                    if (fitEndByte == pos) {
                        unsigned char uc = static_cast<unsigned char>(txt[pos]);
                        size_t seqLen = (uc < 0x80) ? 1 : ((uc & 0xE0) == 0xC0) ? 2 : ((uc & 0xF0) == 0xE0) ? 3 : 4;
                        fitEndByte = std::min(txt.size(), pos + seqLen);
                    }
                    std::string part = txt.substr(pos, fitEndByte - pos);
                    float partWidth = MeasureTextEx(font, part.c_str(), fontSize, 1.0f).x;
                    if (!part.empty()) {
                        curLine.spans.push_back({ part, span.color, span.bold, span.strikethrough });
                        curWidthPx += partWidth;
                    }
                    pos = fitEndByte;
                    if (pos < txt.size()) {
                        wrapped.push_back(std::move(curLine));
                        curLine = TerminalLine{};
                        curWidthPx = 0.0f;
                    }
                }
            }
        }
        wrapped.push_back(std::move(curLine));
    }

    return wrapped;
}

void drawMinimapPanel(
    Font font,
    const term::HudState& hud,
    Rectangle box,
    Vector2 virtualMouse,
    std::string& outClickedCommand)
{
    DrawRectangleRounded(box, 0.03f, 6, { 14, 21, 28, 255 });
    DrawRectangleLinesEx(box, 1.0f, { 55, 85, 98, 255 });
    DrawTextEx(font, normalizeToUtf8(hud.floorLabel).c_str(), { box.x + 12.0f, box.y + 8.0f }, 15.0f, 1.0f, { 95, 230, 225, 255 });

    const float cx = box.x + box.width * 0.5f;
    const float cy = box.y + box.height * 0.52f;
    const float cellW = 46.0f;
    const float cellH = 34.0f;

    Rectangle radarArea = { box.x + 4.0f, box.y + 28.0f, box.width - 8.0f, box.height - 32.0f };
    BeginScissorMode(static_cast<int>(radarArea.x), static_cast<int>(radarArea.y),
                     static_cast<int>(radarArea.width), static_cast<int>(radarArea.height));

    for (const auto& node : hud.minimap) {
        float x1 = cx + node.gridX * cellW;
        float y1 = cy + node.gridY * cellH;
        for (const auto& edge : node.edges) {
            float x2 = cx + (node.gridX + edge.dx) * cellW;
            float y2 = cy + (node.gridY + edge.dy) * cellH;
            ::Color lineCol = edge.locked ? ::Color{ 240, 90, 90, 220 } : ::Color{ 75, 125, 138, 255 };
            DrawLineEx({ x1, y1 }, { x2, y2 }, 2.0f, lineCol);
        }
    }

    const term::MinimapNode* hoveredNode = nullptr;

    for (const auto& node : hud.minimap) {
        float rx = cx + node.gridX * cellW - 14.0f;
        float ry = cy + node.gridY * cellH - 10.0f;
        Rectangle r = { rx, ry, 28.0f, 20.0f };

        bool isHover = CheckCollisionPointRec(virtualMouse, r) && CheckCollisionPointRec(virtualMouse, radarArea);
        if (isHover) {
            hoveredNode = &node;
            if (!node.clickCmd.empty() && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                outClickedCommand = node.clickCmd;
            }
        }

        ::Color fill = node.isCurrent ? ::Color{ 45, 135, 130, 255 }
                     : isHover        ? ::Color{ 36, 62, 74, 255 }
                                      : ::Color{ 24, 38, 48, 255 };

        ::Color border = node.isCurrent       ? ::Color{ 150, 240, 190, 255 }
                       : (isHover && !node.clickCmd.empty()) ? ::Color{ 95, 230, 225, 255 }
                       : node.isLocked        ? ::Color{ 230, 95, 95, 255 }
                                              : ::Color{ 75, 125, 138, 255 };

        DrawRectangleRec(r, fill);
        DrawRectangleLinesEx(r, (node.isCurrent || isHover) ? 2.0f : 1.0f, border);

        if (node.hasMonster) {
            DrawTextEx(font, "!", { rx + 11.0f, ry + 2.0f }, 15.0f, 1.0f, { 250, 95, 95, 255 });
        } else if (node.hasNpc) {
            DrawTextEx(font, "@", { rx + 9.0f, ry + 2.0f }, 15.0f, 1.0f, { 105, 240, 135, 255 });
        } else if (node.hasItems) {
            DrawTextEx(font, "*", { rx + 10.0f, ry + 3.0f }, 15.0f, 1.0f, { 250, 215, 90, 255 });
        }
    }

        // Vis tooltip nederst i radarvinduet ved hover
    if (hoveredNode) {
        std::string tip = hoveredNode->label;
        if (hoveredNode->isLocked) tip += Loc::str("ui.hud.locked_tag", " [Låst]");
        else if (!hoveredNode->clickCmd.empty()) tip += Loc::str("ui.hud.click_to_go", " (Klikk: gå)");

        std::string utfTip = normalizeToUtf8(tip);
        Rectangle tipBg = { box.x + 6.0f, box.y + box.height - 24.0f, box.width - 12.0f, 18.0f };
        DrawRectangleRec(tipBg, { 10, 16, 22, 235 });
        DrawTextEx(font, utfTip.c_str(), { tipBg.x + 6.0f, tipBg.y + 2.0f }, 12.0f, 1.0f, { 224, 237, 239, 255 });
    }

    EndScissorMode();
}

void drawStatusAndInventoryPanel(
    Font font,
    const term::HudState& hud,
    Rectangle box,
    Vector2 virtualMouse,
    std::string& outClickedCommand)
{
    const ::Color panelBg = { 14, 21, 28, 255 };
    const ::Color edge    = { 55, 85, 98, 255 };
    const ::Color accent  = { 95, 230, 225, 255 };
    const ::Color muted   = { 155, 175, 188, 255 };
    const ::Color bright  = { 238, 245, 248, 255 };

    DrawRectangleRounded(box, 0.025f, 6, panelBg);
    DrawRectangleLinesEx(box, 1.0f, edge);

    float x = box.x + 14.0f;
    float y = box.y + 12.0f;
    float innerW = box.width - 28.0f;

    std::string defaultName = Loc::str("ui.hud.employee_default", "ANSATT");
    std::string title = normalizeToUtf8(hud.playerName.empty() ? defaultName : hud.playerName)
                        + "  [LVL " + std::to_string(hud.level) + "]";
    DrawTextEx(font, title.c_str(), { x, y }, 17.0f, 1.0f, bright);
    y += 24.0f;

    float hpRatio = (hud.maxHp > 0) ? std::clamp(static_cast<float>(hud.hp) / hud.maxHp, 0.0f, 1.0f) : 0.0f;

    DrawRectangleRec({ x, y, innerW, 22.0f }, { 38, 16, 20, 255 });
    DrawRectangleRec({ x, y, innerW * hpRatio, 22.0f }, { 145, 36, 44, 255 });
    DrawRectangleLinesEx({ x, y, innerW, 22.0f }, 1.0f, { 205, 75, 85, 255 });
    std::string hpTxt = "HP   " + std::to_string(hud.hp) + " / " + std::to_string(hud.maxHp);
    DrawTextEx(font, hpTxt.c_str(), { x + 9.0f, y + 4.0f }, 15.0f, 1.0f, { 10, 4, 6, 255 });
    DrawTextEx(font, hpTxt.c_str(), { x + 8.0f, y + 3.0f }, 15.0f, 1.0f, { 255, 242, 242, 255 });
    y += 28.0f;

    float mpRatio = (hud.maxMana > 0) ? std::clamp(static_cast<float>(hud.mana) / hud.maxMana, 0.0f, 1.0f) : 0.0f;
    DrawRectangleRec({ x, y, innerW, 22.0f }, { 14, 24, 42, 255 });
    DrawRectangleRec({ x, y, innerW * mpRatio, 22.0f }, { 28, 86, 155, 255 });
    DrawRectangleLinesEx({ x, y, innerW, 22.0f }, 1.0f, { 75, 155, 235, 255 });
    std::string mpTxt = "MANA " + std::to_string(hud.mana) + " / " + std::to_string(hud.maxMana);
    DrawTextEx(font, mpTxt.c_str(), { x + 9.0f, y + 4.0f }, 15.0f, 1.0f, { 5, 8, 16, 255 });
    DrawTextEx(font, mpTxt.c_str(), { x + 8.0f, y + 3.0f }, 15.0f, 1.0f, { 235, 248, 255, 255 });
    y += 30.0f;

    std::string statLine = "AC: " + std::to_string(hud.ac) + "   |   " + hud.bandwidthText;
    DrawTextEx(font, statLine.c_str(), { x, y }, 15.0f, 1.0f, { 250, 218, 95, 255 });
    y += 22.0f;

    std::string wpnLine = normalizeToUtf8(Loc::str("ui.hud.weapon_prefix", "Våpen: ") + hud.equippedWeapon);
    DrawTextEx(font, wpnLine.c_str(), { x, y }, 15.0f, 1.0f, { 110, 240, 140, 255 });
    y += 22.0f;

    DrawLineEx({ x, y }, { x + innerW, y }, 1.0f, edge);
    y += 10.0f;

    //const bool isEn = (Loc::currentLanguage() == Language::English);

    // ROMELEMENTER
    static float roomScrollY = 0.0f;
    static float invScrollY  = 0.0f;

    const float wheel = GetMouseWheelMove();
    const bool isEn = (Loc::currentLanguage() == Language::English);

        // --- SEKSJON 1: I ROMMET (Utganger, NPC-er, Gjenstander) ---
    const char* roomHeader = isEn
        ? "IN ROOM (L-CLICK: ACT | R-CLICK: LOOK)"
        : "I ROMMET (V-KLIKK: HANDLING | H-KLIKK: SE)";
    DrawTextEx(font, normalizeToUtf8(roomHeader).c_str(), { x, y }, 13.0f, 1.0f, accent);
    y += 20.0f;

    const float roomBoxH = 148.0f;
    Rectangle roomArea = { box.x + 4.0f, y, box.width - 8.0f, roomBoxH };
    const float roomContentH = static_cast<float>(hud.roomEntities.size()) * 21.0f;
    const float maxRoomScroll = std::max(0.0f, roomContentH - roomBoxH);

    if (wheel != 0.0f && CheckCollisionPointRec(virtualMouse, roomArea)) {
        roomScrollY = std::clamp(roomScrollY - wheel * 21.0f, 0.0f, maxRoomScroll);
    }
    if (roomScrollY > maxRoomScroll) roomScrollY = maxRoomScroll;

    BeginScissorMode(static_cast<int>(roomArea.x), static_cast<int>(roomArea.y),
                     static_cast<int>(roomArea.width), static_cast<int>(roomArea.height));

    if (hud.roomEntities.empty()) {
        DrawTextEx(font, isEn ? "(Nothing notable)" : "(Ingenting spesielt)", { x, y }, 14.0f, 1.0f, muted);
    } else {
        float itemY = y - roomScrollY;
        for (const auto& ent : hud.roomEntities) {
            if (itemY + 20.0f >= roomArea.y && itemY <= roomArea.y + roomBoxH) {
                Rectangle rowRect = { x - 4.0f, itemY - 1.0f, innerW + 8.0f, 20.0f };
                bool hover = CheckCollisionPointRec(virtualMouse, rowRect) && CheckCollisionPointRec(virtualMouse, roomArea);

                if (hover) {
                    DrawRectangleRec(rowRect, { 28, 46, 56, 255 });
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !ent.leftCmd.empty()) {
                        outClickedCommand = ent.leftCmd;
                    } else if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) && !ent.rightCmd.empty()) {
                        outClickedCommand = ent.rightCmd;
                    }
                }

                std::string prefix = (ent.color == term::Color::Cyan)    ? "-> "
                                   : (ent.color == term::Color::Green)   ? "@  "
                                   : (ent.color == term::Color::Magenta) ? "#  "
                                   : "*  ";
                std::string rowText = normalizeToUtf8(prefix + ent.label);
                ::Color itemCol = hover ? bright : toRaylibColor(ent.color);
                DrawTextEx(font, rowText.c_str(), { x, itemY }, 14.0f, 1.0f, itemCol);
            }
            itemY += 21.0f;
        }
    }
    EndScissorMode();

    y += roomBoxH + 6.0f;
    DrawLineEx({ x, y }, { x + innerW, y }, 1.0f, edge);
    y += 8.0f;

    //ROMELEMENTER SLUTT

        // --- SEKSJON 2: RYGGSEKK ---
    const char* invHeader = isEn
        ? "INVENTORY (L-CLICK: LOOK | R-CLICK: USE)"
        : "RYGGSEKK (V-KLIKK: SE | H-KLIKK: BRUK)";
    DrawTextEx(font, normalizeToUtf8(invHeader).c_str(), { x, y }, 13.0f, 1.0f, accent);
    y += 20.0f;

        const float invBoxH = (box.y + box.height - 6.0f) - y;
    Rectangle invArea = { box.x + 4.0f, y, box.width - 8.0f, invBoxH };
    const float invContentH = static_cast<float>(hud.inventoryEntries.size()) * 23.0f;
    const float maxInvScroll = std::max(0.0f, invContentH - invBoxH);

    if (wheel != 0.0f && CheckCollisionPointRec(virtualMouse, invArea)) {
        invScrollY = std::clamp(invScrollY - wheel * 23.0f, 0.0f, maxInvScroll);
    }
    if (invScrollY > maxInvScroll) invScrollY = maxInvScroll;

    BeginScissorMode(static_cast<int>(invArea.x), static_cast<int>(invArea.y),
                     static_cast<int>(invArea.width), static_cast<int>(invArea.height));

    if (hud.inventoryEntries.empty()) {
        DrawTextEx(font, isEn ? "(Empty)" : "(Tom)", { x, y }, 15.0f, 1.0f, muted);
    } else {
        float itemY = y - invScrollY;
        for (const auto& entry : hud.inventoryEntries) {
            if (itemY + 22.0f >= invArea.y && itemY <= invArea.y + invBoxH) {
                Rectangle rowRect = { x - 4.0f, itemY - 1.0f, innerW + 8.0f, 22.0f };
                bool hover = CheckCollisionPointRec(virtualMouse, rowRect) && CheckCollisionPointRec(virtualMouse, invArea);
                if (hover) {
                    DrawRectangleRec(rowRect, { 28, 46, 56, 255 });
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        outClickedCommand = entry.leftCmd;
                    } else if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
                        outClickedCommand = entry.rightCmd;
                    }
                }
                std::string rowText = normalizeToUtf8(entry.label);
                ::Color col = hover ? bright : toRaylibColor(entry.color);
                DrawTextEx(font, rowText.c_str(), { x, itemY }, 14.0f, 1.0f, col);
            }
            itemY += 23.0f;
        }
    }

    EndScissorMode();
}
#endif

} // namespace

namespace term {

    void setSplashMusic(bool playing) {
    g_splashMusicPlaying.store(playing);
    }

    void triggerGlitch(float intensity, float durationSec) {
    #ifdef USE_RAYLIB_GUI
        g_glitchIntensity.store(intensity);
        g_glitchDuration.store(durationSec);
    #else
        (void)intensity; (void)durationSec;
    #endif
    }

    void playSound(SoundCue cue) {
        if (!gSettings.soundEffects) return;
        if (cue == SoundCue::TypeBlip && !gSettings.typewriterSound) return;
    #ifdef USE_RAYLIB_GUI
        g_pendingSoundMask.fetch_or(1 << static_cast<int>(cue));
    #else
        if (cue == SoundCue::CritSuccess || cue == SoundCue::CritFail) {
            std::cout << "\a" << std::flush;
        }
    #endif
    }



    void triggerShake(float intensity, float durationSec) {
    #ifdef USE_RAYLIB_GUI
        g_shakeIntensity.store(intensity);
        g_shakeDuration.store(durationSec);
    #else
        (void)intensity; (void)durationSec;
    #endif
    }

    void triggerFlash(FlashColor color, float durationSec) {
    #ifdef USE_RAYLIB_GUI
        g_pendingFlashColor.store(static_cast<int>(color));
        g_pendingFlashDuration.store(durationSec);
    #else
        (void)color; (void)durationSec;
    #endif
    }

    void triggerPowerOff(float durationSec) {
    #ifdef USE_RAYLIB_GUI
        g_powerOffDuration.store(durationSec);
        playSound(SoundCue::PowerOff);
    #else
        (void)durationSec;
    #endif
    }


    MouseEvent pollMouse() {
        #ifdef USE_RAYLIB_GUI
            std::lock_guard<std::mutex> lock(g_ioMutex);
            MouseEvent ev = g_mouseState;
            g_mouseState.leftClicked = false;
            g_mouseState.rightClicked = false;
            return ev;
        #else
            return {};
        #endif
    }

    void setHoverRect(float x, float y, float w, float h, bool active) {
    #ifdef USE_RAYLIB_GUI
        std::lock_guard<std::mutex> lock(g_ioMutex);
        g_hoverRect = { x, y, w, h };
        g_hoverRectActive = active;
    #else
        (void)x; (void)y; (void)w; (void)h; (void)active;
    #endif
    }

    void setFullscreenMode(bool enabled) {
        bool wasFullscreen = g_fullscreenMode.exchange(enabled);
        if (wasFullscreen && !enabled) {
            g_ignoreNextEnter = true;
        }
    }

    void updateHud(const HudState& state) {
        std::lock_guard<std::mutex> lock(g_ioMutex);
        g_hudState = state;
    }

    char pollKey() {
    #ifdef USE_RAYLIB_GUI
        std::lock_guard<std::mutex> lock(g_ioMutex);
        if (g_rawKeyQueue.empty()) return 0;
        char k = g_rawKeyQueue.front();
        g_rawKeyQueue.pop();
        return k;
    #else
        return 0;
    #endif
    }

    void overwriteTail(int lineCount, const std::string& text) {
    #ifdef USE_RAYLIB_GUI
        {
            std::lock_guard<std::mutex> lock(g_ioMutex);
            for (int i = 0; i < lineCount && g_lines.size() > 1; ++i) {
                g_lines.pop_back();
            }
            g_lines.back().spans.clear();
        }
        appendToBuffer(text);
    #else
        for (int i = 0; i < lineCount; ++i) {
            std::cout << "\033[1A\033[2K";
        }
        std::cout << text << std::flush;
    #endif
    }

    void init() {
    #ifdef USE_RAYLIB_GUI
        if (!g_origCoutBuf) {
            g_origCoutBuf = std::cout.rdbuf(&g_termBuf);
        }
    #endif
    }

    void shutdown() {
        g_appRunning = false;
        g_inputCv.notify_all();
    #ifdef USE_RAYLIB_GUI
        if (g_origCoutBuf) {
            std::cout.rdbuf(g_origCoutBuf);
            g_origCoutBuf = nullptr;
        }
    #endif
    }

    void print(const std::string& text) {
    #ifdef USE_RAYLIB_GUI
        appendToBuffer(text);
    #else
        std::cout << text << std::flush;
    #endif
    }

    void println(const std::string& text) {
        print(text + "\n");
    }

    void clear() {
    #ifdef USE_RAYLIB_GUI
        std::lock_guard<std::mutex> lock(g_ioMutex);
        g_lines.clear();
        g_lines.emplace_back();
        while (!g_rawKeyQueue.empty()) g_rawKeyQueue.pop();
        g_hoverRectActive = false;
        g_mouseState.leftClicked = false;
        g_mouseState.rightClicked = false;
        g_scrollToBottom = true;
    #else
        std::cout << "\033[2J\033[H" << std::flush;
    #endif
    }


    void setQuickActions(const std::vector<std::string>& actions) {
        std::lock_guard<std::mutex> lock(g_ioMutex);
        g_quickActions = actions;
    }

    std::vector<std::string> getQuickActions() {
        std::lock_guard<std::mutex> lock(g_ioMutex);
        return g_quickActions;
    }

    bool readLine(std::string& outLine) {
    #ifdef USE_RAYLIB_GUI
        g_waitingForLine = true;
        std::unique_lock<std::mutex> lock(g_ioMutex);
        g_inputCv.wait(lock, [] { return !g_inputQueue.empty() || !g_appRunning; });
        g_waitingForLine = false;
        if (!g_appRunning && g_inputQueue.empty()) return false;

        outLine = std::move(g_inputQueue.front());
        g_inputQueue.pop();
        return true;
    #else
        return static_cast<bool>(std::getline(std::cin, outLine));
    #endif
    }

    int runMainLoop(int (*gameEntry)(int, char**), int argc, char** argv) {
    #ifndef USE_RAYLIB_GUI
        return gameEntry(argc, argv);
    #else
        constexpr float kVirtualW = 1280.0f;
        constexpr float kVirtualH = 800.0f;

        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
        steam::init();
        InitWindow(static_cast<int>(kVirtualW), static_cast<int>(kVirtualH), "MIMIR OS // Text Adventure");

        if (FileExists("assets/MimirIcon.png")) {
            Image icon = LoadImage("assets/MimirIcon.png");
            SetWindowIcon(icon);
            UnloadImage(icon);
        }

        SetTargetFPS(60);

        InitAudioDevice();

        // --- MIDI & SOUNDFONT SETUP (after InitAudioDevice()) ---
        const int midiSampleRate = 44100;
        const int midiBufferSize = 4096;
        SetAudioStreamBufferSizeDefault(midiBufferSize);
        AudioStream midiStream = LoadAudioStream(midiSampleRate, 16, 2); // Stereo (2 channels)
        SetAudioStreamVolume(midiStream, 0.35f);
        PlayAudioStream(midiStream);

        tsf* g_tsf = nullptr;
        tml_message* g_midiHead = nullptr;
        tml_message* g_midiCurrent = nullptr;
        double g_midiTimeMs = 0.0;
        float g_midiGain = 0.0f;

        const char* sfCandidates[]  = {
            "assets/TimGM6mb.sf2",
            "../assets/TimGM6mb.sf2",
            "../../assets/TimGM6mb.sf2"
        };

        const char* midCandidates[] = {
            "music/Emergency_Recovery_Protocol.mid",
            "../music/Emergency_Recovery_Protocol.mid",
            "../../music/Emergency_Recovery_Protocol.mid"
        };

        for (const char* path : sfCandidates) {
            if (FileExists(path)) {
                g_tsf = tsf_load_filename(path);
                break;
            }
        }
        for (const char* path : midCandidates) {
            if (FileExists(path)) {
                g_midiHead = tml_load_filename(path);
                g_midiCurrent = g_midiHead;
                break;
            }
        }

        if (g_tsf) {
            tsf_channel_set_bank_preset(g_tsf, 9, 128, 0); // Channel 10 (index 9) = standard GM percussion
            tsf_set_output(g_tsf, TSF_STEREO_INTERLEAVED, midiSampleRate, -6.0f);
        }

        std::vector<short> midiAudioBuf(midiBufferSize * 2, 0); // * 2 for stereo


        Sound sfxTick   = createRetroTone(950.0f, 650.0f, 0.025f, 0.12f, true);  // Crisp mechanical click
        //Sound sfxCrit = createPowTone(0.32f, 0.32f); // Punchy retro POW! impact
        Sound sfxCrit = createPowTone(0.32f, 0.32f); // Punchy retro POW! impact
        Sound sfxFumble = createRetroTone(220.0f, 75.0f, 0.35f, 0.28f, true);    // Low descending buzz
        Sound sfxHit    = createRetroTone(140.0f, 45.0f, 0.18f, 0.30f, false);   // Heavy thud

        Sound sfxPowerOn  = createRetroTone(65.0f, 240.0f, 0.45f, 0.16f, false); // Myk CRT-oppvarming
        Sound sfxPowerOff = createRetroTone(320.0f, 45.0f, 0.35f, 0.20f, false); // Strømmen kuttes
        Sound sfxTypeBlip = createRetroTone(1350.0f, 1100.0f, 0.009f, 0.055f, true); // Lavt, skarpt tastatur-/terminal-klik


        if (gSettings.soundEffects) PlaySound(sfxPowerOn);

        Font monoFont = loadBestMonospaceFont(20);

        RenderTexture2D crtTarget = LoadRenderTexture(static_cast<int>(kVirtualW), static_cast<int>(kVirtualH));
        SetTextureFilter(crtTarget.texture, TEXTURE_FILTER_BILINEAR);

        Shader crtShader = { 0 };
        int timeLoc = -1;
        int resLoc = -1;
        const char* shaderCandidates[] = { "assets/crt.fs", "../assets/crt.fs", "../../assets/crt.fs" };
        for (const char* sp : shaderCandidates) {
            if (FileExists(sp)) {
                crtShader = LoadShader(nullptr, sp);
                timeLoc = GetShaderLocation(crtShader, "time");
                resLoc = GetShaderLocation(crtShader, "resolution");
                float res[2] = { kVirtualW, kVirtualH };
                if (resLoc != -1) SetShaderValue(crtShader, resLoc, res, SHADER_UNIFORM_VEC2);
                break;
            }
        }

        init();
        std::thread gameThread([&]() {
            gameEntry(argc, argv);
            g_appRunning = false;
        });

        std::string currentInput;
        std::vector<std::string> cmdHistory;
        int historyIdx = -1;
        float scrollOffsetY = 0.0f;

        while (!WindowShouldClose() && g_appRunning) {
            steam::runCallbacks();

            const bool fullscreen = g_fullscreenMode.load();
            const bool waitingForLine = g_waitingForLine.load();

            const float winW = static_cast<float>(GetScreenWidth());
            const float winH = static_cast<float>(GetScreenHeight());
            const float scale = std::min(winW / kVirtualW, winH / kVirtualH);
            const float offsetX = (winW - kVirtualW * scale) * 0.5f;
            const float offsetY = (winH - kVirtualH * scale) * 0.5f;
            Vector2 rawMouse = GetMousePosition();
            Vector2 virtualMouse = { (rawMouse.x - offsetX) / scale, (rawMouse.y - offsetY) / scale };

            {
                std::lock_guard<std::mutex> lock(g_ioMutex);
                g_mouseState.x = virtualMouse.x;
                g_mouseState.y = virtualMouse.y;
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))  g_mouseState.leftClicked = true;
                if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) g_mouseState.rightClicked = true;
            }

            int codepoint = GetCharPressed();
            while (codepoint > 0) {
                if (codepoint >= 32 && !fullscreen && waitingForLine) {
                    int byteCount = 0;
                    const char* utf8 = CodepointToUTF8(codepoint, &byteCount);
                    currentInput.append(utf8, byteCount);
                }
                codepoint = GetCharPressed();
            }

            if (!waitingForLine) {
                if (IsKeyPressed(KEY_SPACE))  pushRawKey(' ');
                if (IsKeyPressed(KEY_UP))     pushRawKey('W');
                if (IsKeyPressed(KEY_DOWN))   pushRawKey('S');
                if (IsKeyPressed(KEY_LEFT))   pushRawKey('A');
                if (IsKeyPressed(KEY_RIGHT))  pushRawKey('D');
                if (IsKeyPressed(KEY_ESCAPE)) pushRawKey(27);
                if (IsKeyPressed(KEY_W))      pushRawKey('w');
                if (IsKeyPressed(KEY_S))      pushRawKey('s');
                if (IsKeyPressed(KEY_A))      pushRawKey('a');
                if (IsKeyPressed(KEY_D))      pushRawKey('d');
                if (IsKeyPressed(KEY_Q))      pushRawKey('q');
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) pushRawKey('\n');
                if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1))     pushRawKey('1');
                if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2))     pushRawKey('2');
                if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3))     pushRawKey('3');
                if (IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4))     pushRawKey('4');
            }


            if (!fullscreen && waitingForLine) {
                if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
                    while (!currentInput.empty()) {
                        unsigned char last = static_cast<unsigned char>(currentInput.back());
                        currentInput.pop_back();
                        if ((last & 0xC0) != 0x80) break;
                    }
                }

                if (IsKeyPressed(KEY_UP) && !cmdHistory.empty()) {
                    if (historyIdx < 0) historyIdx = static_cast<int>(cmdHistory.size()) - 1;
                    else if (historyIdx > 0) historyIdx--;
                    currentInput = cmdHistory[historyIdx];
                }
                if (IsKeyPressed(KEY_DOWN) && historyIdx >= 0) {
                    historyIdx++;
                    if (historyIdx >= static_cast<int>(cmdHistory.size())) {
                        historyIdx = -1;
                        currentInput.clear();
                    } else {
                        currentInput = cmdHistory[historyIdx];
                    }
                }
            }

            auto submitCommand = [&](const std::string& cmd) {
                appendToBuffer("\033[32m> " + cmd + "\033[0m\n");
                if (!cmd.empty()) cmdHistory.push_back(cmd);
                historyIdx = -1;
                {
                    std::lock_guard<std::mutex> lock(g_ioMutex);
                    g_inputQueue.push(cmd);
                }
                g_inputCv.notify_one();
            };

            if (!fullscreen && waitingForLine && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) {
                if (!g_ignoreNextEnter.exchange(false)) {
                    submitCommand(currentInput);
                    currentInput.clear();
                }
            }

            const float lineHeight = 25.0f;
            float wheel = GetMouseWheelMove();
            if (wheel != 0.0f && !fullscreen && virtualMouse.x < 934.0f) {
                scrollOffsetY -= wheel * lineHeight * 3.0f;
                if (scrollOffsetY > 0.0f) scrollOffsetY = 0.0f;
            }
            if (!fullscreen) {
                if (IsKeyPressed(KEY_PAGE_UP) || IsKeyPressedRepeat(KEY_PAGE_UP)) {
                    scrollOffsetY -= lineHeight * 10.0f;
                }
                if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN)) {
                    scrollOffsetY += lineHeight * 10.0f;
                    if (scrollOffsetY > 0.0f) scrollOffsetY = 0.0f;
                }
            }

            // ================= 1. RENDER INSIDE VIRTUAL CRT GLASS =================
            BeginTextureMode(crtTarget);

            const float bezel      = 26.0f;
            const float screenX    = bezel;
            const float screenY    = bezel;
            const float screenW    = kVirtualW - bezel * 2.0f;
            const float screenH    = kVirtualH - bezel * 2.0f;
            const float sidebarW   = 320.0f;
            const float mainW      = fullscreen ? screenW : (screenW - sidebarW - 12.0f);
            const float sidebarX   = screenX + mainW + 12.0f;
            const float fontSize   = 18.0f;
            const float margin     = screenX + (fullscreen ? 42.0f : 16.0f);
            const float bottomBarH = fullscreen ? 0.0f : 88.0f;

            const ::Color bg          = { 10, 14, 20, 255 };
            const ::Color panel       = { 16, 23, 31, 255 };
            const ::Color panelRaised = { 22, 32, 42, 255 };
            const ::Color edge        = { 43, 68, 79, 255 };
            const ::Color accent      = { 76, 210, 205, 255 };
            const ::Color muted       = { 112, 137, 148, 255 };
            const ::Color bright      = { 224, 237, 239, 255 };

            ClearBackground(bg);

            // Top Header Bar
            DrawRectangle(static_cast<int>(screenX), static_cast<int>(screenY),
                        static_cast<int>(mainW), 48, panel);
            DrawRectangleLinesEx({ screenX, screenY, mainW, 48.0f }, 1.0f, edge);
            DrawCircle(static_cast<int>(screenX + 20), static_cast<int>(screenY + 24), 5.0f, accent);
            DrawTextEx(monoFont, "MIMIR OS", { screenX + 36.0f, screenY + 13.0f }, 18.0f, 1.0f, bright);
            DrawTextEx(monoFont, "/  TEXT ADVENTURE", { screenX + 132.0f, screenY + 16.0f }, 12.0f, 1.0f, muted);

            const char* liveLabel = g_appRunning ? "● ONLINE" : "● OFFLINE";
            Vector2 liveSize = MeasureTextEx(monoFont, liveLabel, 12.0f, 1.0f);
            DrawTextEx(monoFont, liveLabel, { screenX + mainW - liveSize.x - 14.0f, screenY + 17.0f },
                    12.0f, 1.0f, g_appRunning ? accent : muted);

            // Main Transcript Panel
            const float outputTop    = screenY + 56.0f;
            const float outputBottom = fullscreen
                ? (screenY + screenH)
                : (screenY + screenH - bottomBarH - 8.0f);
            DrawRectangleRounded({ screenX, outputTop, mainW, outputBottom - outputTop }, 0.02f, 8, panel);
            DrawRectangleLinesEx({ screenX, outputTop, mainW, outputBottom - outputTop }, 1.0f, edge);

            std::vector<TerminalLine> rawSnapshot;
            std::vector<std::string> actionsCopy;
            HudState hudCopy;
            {
                std::lock_guard<std::mutex> lock(g_ioMutex);
                rawSnapshot = g_lines;
                actionsCopy = g_quickActions;
                hudCopy = g_hudState;
                if (g_scrollToBottom || fullscreen) {
                    scrollOffsetY = 0.0f;
                    g_scrollToBottom = false;
                }
            }

            const float textMaxWidth = (screenX + mainW - 36.0f) - margin;
            const std::vector<TerminalLine> displayLines = fullscreen
                ? rawSnapshot
                : buildWrappedLines(rawSnapshot, monoFont, fontSize, textMaxWidth);

            const float contentH = displayLines.size() * lineHeight;
            const float viewH = outputBottom - outputTop - 12.0f;
            const float maxScrollUp = std::max(0.0f, contentH - viewH);
            if (scrollOffsetY < -maxScrollUp) scrollOffsetY = -maxScrollUp;

            BeginScissorMode(static_cast<int>(screenX + 8), static_cast<int>(outputTop + 6),
                            static_cast<int>(mainW - 16), static_cast<int>(outputBottom - outputTop - 12));
            {
                float startY = fullscreen
                    ? (outputTop + 26.0f)
                    : (viewH - contentH + outputTop + 6.0f - scrollOffsetY);
                if (startY > outputTop + 6.0f && !fullscreen) startY = outputTop + 6.0f;
                
                if (g_hoverRectActive) {
                    DrawRectangleRounded(g_hoverRect, 0.25f, 6, { 28, 52, 64, 255 });
                    DrawRectangleLinesEx(g_hoverRect, 1.0f, accent);
                }

                for (size_t i = 0; i < displayLines.size(); ++i) {
                    float y = startY + i * lineHeight;
                    if (y + lineHeight < outputTop || y > outputBottom) continue;

                    float x = margin;
                    for (const auto& span : displayLines[i].spans) {
                        ::Color col = toRaylibColor(span.color);
                        DrawTextEx(monoFont, span.text.c_str(), { x, y }, fontSize, 1.0f, col);
                        Vector2 sz = MeasureTextEx(monoFont, span.text.c_str(), fontSize, 1.0f);
                        if (span.strikethrough) {
                            DrawLineEx({ x, y + fontSize * 0.55f }, { x + sz.x, y + fontSize * 0.55f }, 2.0f, col);
                        }
                        x += sz.x;
                    }
                }
            }
            EndScissorMode();

            if (!fullscreen && contentH > viewH) {
                float trackX = screenX + mainW - 8.0f;
                float trackY = outputTop + 10.0f;
                float trackH = viewH - 8.0f;
                float thumbH = std::max(24.0f, trackH * (viewH / contentH));
                float scrollRatio = (maxScrollUp > 0.0f) ? (1.0f - (-scrollOffsetY / maxScrollUp)) : 1.0f;
                float thumbY = trackY + (trackH - thumbH) * scrollRatio;
                DrawRectangleRounded({ trackX, trackY, 4.0f, trackH }, 0.5f, 4, { 24, 34, 44, 255 });
                DrawRectangleRounded({ trackX, thumbY, 4.0f, thumbH }, 0.5f, 4, accent);
            }

            if (!fullscreen) {
                float barY = screenY + screenH - bottomBarH;
                DrawRectangleRounded({ screenX, barY, mainW, bottomBarH }, 0.04f, 8, panel);
                DrawRectangleLinesEx({ screenX, barY, mainW, bottomBarH }, 1.0f, edge);
                DrawTextEx(monoFont, "QUICK", { margin, barY + 12.0f }, 11.0f, 1.0f, muted);

                float btnX = margin + 52.0f;
                for (const auto& act : actionsCopy) {
                    const float buttonWidth = std::max(72.0f, MeasureTextEx(monoFont, act.c_str(), 14.0f, 1.0f).x + 24.0f);
                    Rectangle btnRect = { btnX, barY + 6.0f, buttonWidth, 28.0f };
                    const bool hover = CheckCollisionPointRec(virtualMouse, btnRect);
                    DrawRectangleRounded(btnRect, 0.35f, 8, hover ? ::Color{ 35, 69, 76, 255 } : panelRaised);
                    DrawRectangleLinesEx(btnRect, 1.0f, hover ? accent : edge);
                    DrawTextEx(monoFont, act.c_str(), { btnX + 12.0f, barY + 13.0f }, 14.0f, 1.0f, hover ? bright : accent);

                    if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && waitingForLine) {
                        submitCommand(act);
                    }
                    btnX += buttonWidth + 8.0f;
                }

                DrawRectangleRounded({ margin, barY + 44.0f, 3.0f, 24.0f }, 0.5f, 4, accent);
                const std::string cursor = (static_cast<int>(GetTime() * 2.0) % 2 == 0) ? "_" : " ";
                const std::string promptLine = ">  " + currentInput + cursor;
                DrawTextEx(monoFont, promptLine.c_str(), { margin + 12.0f, barY + 46.0f },
                        19.0f, 1.0f, { 139, 232, 181, 255 });

                const float minimapH = 240.0f;
                const float statusY  = screenY + minimapH + 10.0f;
                const float statusH  = screenH - minimapH - 10.0f;
                std::string clickedSidebarCmd;

                                drawMinimapPanel(monoFont, hudCopy, { sidebarX, screenY, sidebarW, minimapH },
                                 virtualMouse, clickedSidebarCmd);
                drawStatusAndInventoryPanel(monoFont, hudCopy, { sidebarX, statusY, sidebarW, statusH },
                                            virtualMouse, clickedSidebarCmd);

                if (!clickedSidebarCmd.empty() && waitingForLine) {
                    submitCommand(clickedSidebarCmd);
                }
            }

                        static Texture2D splashTex = { 0 };
            static std::string loadedSplashPath;

            if (g_imageSplashActive.load()) {
                std::string imgPath, capTxt, promptTxt;
                {
                    std::lock_guard<std::mutex> lock(g_ioMutex);
                    imgPath   = g_splashImagePath;
                    capTxt    = g_splashCaption;
                    promptTxt = g_splashPrompt;
                }

                if (loadedSplashPath != imgPath) {
                    if (splashTex.id > 0) {
                        UnloadTexture(splashTex);
                        splashTex = { 0 };
                    }
                    if (!imgPath.empty() && FileExists(imgPath.c_str())) {
                        splashTex = LoadTexture(imgPath.c_str());
                        SetTextureFilter(splashTex, TEXTURE_FILTER_POINT);
                    }
                    loadedSplashPath = imgPath;
                }

                DrawRectangle(static_cast<int>(screenX), static_cast<int>(screenY),
                              static_cast<int>(screenW), static_cast<int>(screenH), bg);

                if (splashTex.id > 0) {
                    float maxW = screenW * 0.78f;
                    float maxH = screenH * 0.72f;
                    float imgScale = std::min(maxW / splashTex.width, maxH / splashTex.height);
                    float drawW = splashTex.width * imgScale;
                    float drawH = splashTex.height * imgScale;
                    float drawX = screenX + (screenW - drawW) * 0.5f;
                    float drawY = screenY + (screenH - drawH) * 0.38f;

                    DrawRectangleLinesEx({ drawX - 4.0f, drawY - 4.0f, drawW + 8.0f, drawH + 8.0f }, 2.0f, accent);
                    DrawTextureEx(splashTex, { drawX, drawY }, 0.0f, imgScale, ::Color{ 255, 255, 255, 255 });

                    Vector2 capSz = MeasureTextEx(monoFont, capTxt.c_str(), 20.0f, 1.0f);
                    DrawTextEx(monoFont, capTxt.c_str(),
                               { screenX + (screenW - capSz.x) * 0.5f, drawY + drawH + 22.0f },
                               20.0f, 1.0f, ::Color{ 245, 210, 85, 255 });

                    Vector2 prmSz = MeasureTextEx(monoFont, promptTxt.c_str(), 16.0f, 1.0f);
                    DrawTextEx(monoFont, promptTxt.c_str(),
                               { screenX + (screenW - prmSz.x) * 0.5f, drawY + drawH + 54.0f },
                               16.0f, 1.0f, muted);
                }
            } else if (splashTex.id > 0) {
                UnloadTexture(splashTex);
                splashTex = { 0 };
                loadedSplashPath.clear();
            }

            EndTextureMode();

            // Poll pending audio cues
            int soundMask = g_pendingSoundMask.exchange(0);

            if (soundMask & (1 << static_cast<int>(SoundCue::DiceTick))) {
                float pitch = 0.92f + static_cast<float>(GetRandomValue(0, 16)) / 100.0f; // 0.92 - 1.08
                SetSoundPitch(sfxTick, pitch);
                PlaySound(sfxTick);
            }
            if (soundMask & (1 << static_cast<int>(SoundCue::CritSuccess))) {
                PlaySound(sfxCrit);
            }
            if (soundMask & (1 << static_cast<int>(SoundCue::CritFail))) {
                PlaySound(sfxFumble);
            }
            if (soundMask & (1 << static_cast<int>(SoundCue::HeavyHit))) {
                float pitch = 0.90f + static_cast<float>(GetRandomValue(0, 20)) / 100.0f; // 0.90 - 1.10
                SetSoundPitch(sfxHit, pitch);
                PlaySound(sfxHit);
            }
            if (soundMask & (1 << static_cast<int>(SoundCue::PowerOff))) {
                PlaySound(sfxPowerOff);
            }
            if (soundMask & (1 << static_cast<int>(SoundCue::TypeBlip))) {
                float pitch = 0.94f + static_cast<float>(GetRandomValue(0, 12)) / 100.0f; // 0.94 - 1.06
                SetSoundPitch(sfxTypeBlip, pitch);
                PlaySound(sfxTypeBlip);
            }

            // --- UPDATE MIDI STREAM ---
            if (g_tsf && g_midiHead && IsAudioStreamProcessed(midiStream)) {
                const bool wantMusic = g_splashMusicPlaying.load() && gSettings.soundEffects;
                const float bufferSec = static_cast<float>(midiBufferSize) / midiSampleRate; // ~0.093s per buffer
                const float fadeSpeed = 1.0f / 0.8f; // 0.8 second fade-out (adjust to taste)

                if (wantMusic) {
                    g_midiGain = std::min(1.0f, g_midiGain + bufferSec * 4.0f); // Quick 0.25s fade-in
                } else {
                    g_midiGain = std::max(0.0f, g_midiGain - bufferSec * fadeSpeed);
                }

                if (g_midiGain > 0.001f) {
                    int sampleBlock = 64;
                    for (int offset = 0; offset < midiBufferSize; offset += sampleBlock) {
                        int count = std::min(sampleBlock, midiBufferSize - offset);
                        g_midiTimeMs += (count * 1000.0) / midiSampleRate;

                        if (!g_midiCurrent) {
                            g_midiCurrent = g_midiHead;
                            g_midiTimeMs = 0.0;
                            tsf_note_off_all(g_tsf);
                        }

                        while (g_midiCurrent && g_midiCurrent->time <= g_midiTimeMs) {
                            switch (g_midiCurrent->type) {
                                case TML_PROGRAM_CHANGE:
                                    tsf_channel_set_presetnumber(g_tsf, g_midiCurrent->channel, g_midiCurrent->program, (g_midiCurrent->channel == 9));
                                    break;
                                case TML_NOTE_ON:
                                    tsf_channel_note_on(g_tsf, g_midiCurrent->channel, g_midiCurrent->key, g_midiCurrent->velocity / 127.0f);
                                    break;
                                case TML_NOTE_OFF:
                                    tsf_channel_note_off(g_tsf, g_midiCurrent->channel, g_midiCurrent->key);
                                    break;
                                case TML_PITCH_BEND:
                                    tsf_channel_set_pitchwheel(g_tsf, g_midiCurrent->channel, g_midiCurrent->pitch_bend);
                                    break;
                                case TML_CONTROL_CHANGE:
                                    tsf_channel_midi_control(g_tsf, g_midiCurrent->channel, g_midiCurrent->control, g_midiCurrent->control_value);
                                    break;
                            }
                            g_midiCurrent = g_midiCurrent->next;
                        }

                        tsf_render_short(g_tsf, midiAudioBuf.data() + (offset * 2), count, 0);
                    }

                    // Apply fade gain to the rendered stereo samples
                    if (g_midiGain < 0.999f) {
                        for (short& s : midiAudioBuf) {
                            s = static_cast<short>(s * g_midiGain);
                        }
                    }
                } else {
                    // Only silence & rewind once the fade-out has completely finished
                    if (g_midiCurrent != g_midiHead) {
                        tsf_note_off_all(g_tsf);
                        g_midiCurrent = g_midiHead;
                        g_midiTimeMs = 0.0;
                    }
                    std::fill(midiAudioBuf.begin(), midiAudioBuf.end(), 0);
                }

                UpdateAudioStream(midiStream, midiAudioBuf.data(), midiBufferSize);
            }

            // Update CRT screen shake offset
            static float activeShakeTimer = 0.0f;
            static float activeShakeMag = 0.0f;
            float newDur = g_shakeDuration.exchange(0.0f);
            if (newDur > 0.0f) {
                activeShakeTimer = newDur;
                activeShakeMag = g_shakeIntensity.load();
            }

            float shakeX = 0.0f;
            float shakeY = 0.0f;
            if (activeShakeTimer > 0.0f) {
                activeShakeTimer -= GetFrameTime();
                float decay = std::max(0.0f, activeShakeTimer / 0.25f);
                float mag = activeShakeMag * decay * scale;
                shakeX = static_cast<float>(GetRandomValue(-100, 100)) / 100.0f * mag;
                shakeY = static_cast<float>(GetRandomValue(-100, 100)) / 100.0f * mag;
            }


            // ================= 2. PRESENT CRT GLASS + DIEGETIC BEZEL =================
            BeginDrawing();
            ClearBackground({ 8, 9, 12, 255 });

            if (crtShader.id > 0) {
                static float powerOnTimer = 0.0f;
                constexpr float kPowerOnDuration = 0.60f;
                if (powerOnTimer < kPowerOnDuration) {
                    powerOnTimer += GetFrameTime();
                }
                float powerAmount = std::clamp(powerOnTimer / kPowerOnDuration, 0.0f, 1.0f);

                // Sjekk om spilleren har valgt avslutt (power-off collapse)
                static float powerOffTimer = 0.0f;
                static float powerOffMax = 0.0f;
                float reqOff = g_powerOffDuration.exchange(0.0f);
                if (reqOff > 0.0f) {
                    powerOffTimer = reqOff;
                    powerOffMax = reqOff;
                }
                if (powerOffTimer > 0.0f) {
                    powerOffTimer = std::max(0.0f, powerOffTimer - GetFrameTime());
                    powerAmount = (powerOffMax > 0.0f) ? (powerOffTimer / powerOffMax) : 0.0f;
                }

                int powerLoc = GetShaderLocation(crtShader, "powerAmount");
                if (powerLoc != -1) SetShaderValue(crtShader, powerLoc, &powerAmount, SHADER_UNIFORM_FLOAT);
    

                float t = static_cast<float>(GetTime());
                if (timeLoc != -1) SetShaderValue(crtShader, timeLoc, &t, SHADER_UNIFORM_FLOAT);
                int themeLoc  = GetShaderLocation(crtShader, "themeMode");
                int curveLoc  = GetShaderLocation(crtShader, "crtCurvature");
                int scanLoc   = GetShaderLocation(crtShader, "scanlineStrength");
                int glitchLoc = GetShaderLocation(crtShader, "glitchStrength");

                int themeVal   = static_cast<int>(gSettings.theme);
                float curveVal = gSettings.crtCurvature;
                float scanVal  = gSettings.crtScanlines;

                static float activeGlitchTimer  = 0.0f;
                static float activeGlitchMaxDur = 1.0f;
                static float activeGlitchPeak   = 0.0f;

                float newGlitchDur = g_glitchDuration.exchange(0.0f);
                if (newGlitchDur > 0.0f) {
                    activeGlitchTimer  = newGlitchDur;
                    activeGlitchMaxDur = newGlitchDur;
                    activeGlitchPeak   = g_glitchIntensity.load();
                }

                float burstGlitch = 0.0f;
                if (activeGlitchTimer > 0.0f) {
                    activeGlitchTimer -= GetFrameTime();
                    float ratio = std::clamp(activeGlitchTimer / activeGlitchMaxDur, 0.0f, 1.0f);
                    burstGlitch = activeGlitchPeak * ratio;
                }

                float totalGlitch = std::max(hudCopy.ambientInstability, burstGlitch);

                if (themeLoc  != -1) SetShaderValue(crtShader, themeLoc,  &themeVal,    SHADER_UNIFORM_INT);
                if (curveLoc  != -1) SetShaderValue(crtShader, curveLoc,  &curveVal,    SHADER_UNIFORM_FLOAT);
                if (scanLoc   != -1) SetShaderValue(crtShader, scanLoc,   &scanVal,     SHADER_UNIFORM_FLOAT);
                if (glitchLoc != -1) SetShaderValue(crtShader, glitchLoc, &totalGlitch, SHADER_UNIFORM_FLOAT);
                BeginShaderMode(crtShader);
            }

            Rectangle srcRect = { 0.0f, 0.0f, kVirtualW, -kVirtualH };
                    
            const float drawX = offsetX + shakeX;
            const float drawY = offsetY + shakeY;

            Rectangle dstRect = { drawX, drawY, kVirtualW * scale, kVirtualH * scale };

            DrawTexturePro(crtTarget.texture, srcRect, dstRect, { 0.0f, 0.0f }, 0.0f, ::Color{ 255, 255, 255, 255 });

            if (crtShader.id > 0) {
                EndShaderMode();
            }

            static term::FlashColor activeFlash = term::FlashColor::None;
            static float activeFlashTimer = 0.0f;
            static float activeFlashMaxDur = 0.25f;

            float newFlashDur = g_pendingFlashDuration.exchange(0.0f);
            if (newFlashDur > 0.0f) {
                activeFlash = static_cast<term::FlashColor>(g_pendingFlashColor.load());
                activeFlashTimer = newFlashDur;
                activeFlashMaxDur = newFlashDur;
            }

            if (activeFlashTimer > 0.0f && activeFlash != term::FlashColor::None) {
                activeFlashTimer -= GetFrameTime();
                float ratio = std::clamp(activeFlashTimer / activeFlashMaxDur, 0.0f, 1.0f);
                unsigned char alpha = static_cast<unsigned char>(ratio * ratio * 95.0f);

                ::Color flashCol = { 0, 0, 0, 0 };
                if (activeFlash == term::FlashColor::CritGold)       flashCol = { 255, 220, 90, alpha };
                else if (activeFlash == term::FlashColor::DamageRed) flashCol = { 245, 55, 55, alpha };
                else if (activeFlash == term::FlashColor::HealGreen) flashCol = { 80, 240, 140, alpha };

                DrawRectangleRec(dstRect, flashCol);
            }

            const float b = bezel * scale;
            DrawRectangleLinesEx({ drawX, drawY, kVirtualW * scale, kVirtualH * scale }, b, { 34, 38, 44, 255 });
            DrawRectangleLinesEx({ drawX + b - 3.0f, drawY + b - 3.0f,
                                (kVirtualW - bezel * 2.0f) * scale + 6.0f,
                                (kVirtualH - bezel * 2.0f) * scale + 6.0f },
                                3.0f, { 18, 21, 25, 255 });

            DrawTextEx(monoFont, "MIMIR-TRON 9000 // CRT-14",
                    { drawX + 34.0f * scale, drawY + (kVirtualH - 19.0f) * scale },
                    12.0f * scale, 1.0f, { 130, 138, 145, 255 });
            DrawCircle(static_cast<int>(drawX + (kVirtualW - 44.0f) * scale),
                    static_cast<int>(drawY + (kVirtualH - 13.0f) * scale),
                    4.5f * scale, { 80, 235, 120, 255 });
            DrawRectangle(static_cast<int>(drawX + (kVirtualW - 75.0f) * scale),
                        static_cast<int>(drawY + (kVirtualH - 16.0f) * scale),
                        static_cast<int>(16.0f * scale),
                        static_cast<int>(6.0f * scale), { 55, 62, 70, 255 });

            EndDrawing();
        }

        shutdown();
        if (gameThread.joinable()) gameThread.join();
        if (crtShader.id > 0) UnloadShader(crtShader);
        UnloadRenderTexture(crtTarget);
        if (monoFont.texture.id != GetFontDefault().texture.id) UnloadFont(monoFont);
        
        UnloadSound(sfxTick);
        UnloadSound(sfxCrit);
        UnloadSound(sfxFumble);
        UnloadSound(sfxHit);
        UnloadSound(sfxPowerOn);
        UnloadSound(sfxPowerOff);
        UnloadSound(sfxTypeBlip);

        UnloadAudioStream(midiStream);
        if (g_midiHead) tml_free(g_midiHead);
        if (g_tsf) tsf_close(g_tsf);

        CloseAudioDevice();
        
        CloseWindow();
        steam::shutdown();
        return 0;
    #endif
    }

        void showImageSplash(const std::string& imagePath, const std::string& caption, const std::string& promptText) {
    #ifdef USE_RAYLIB_GUI
        if (!FileExists(imagePath.c_str())) {
            return;
        }
        {
            std::lock_guard<std::mutex> lock(g_ioMutex);
            g_splashImagePath = imagePath;
            g_splashCaption   = normalizeToUtf8(caption);
            g_splashPrompt    = normalizeToUtf8(promptText);
            while (!g_rawKeyQueue.empty()) g_rawKeyQueue.pop();
        }
        g_imageSplashActive.store(true);

        while (g_appRunning.load() && g_imageSplashActive.load()) {
            char k = pollKey();
            if (k == '\n' || k == '\r' || k == ' ' || k == 27) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }

        g_imageSplashActive.store(false);
        term::clear();
    #else
        (void)imagePath;
        (void)caption;
        (void)promptText;
    #endif
    }

} // namespace term
