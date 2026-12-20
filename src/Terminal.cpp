#include "Terminal.h"
#include "SteamIntegration.h"
#include "GameSettings.h"
#include <iostream>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <thread>
#include <atomic>
#include <algorithm>
#include <streambuf>

#ifdef USE_RAYLIB_GUI
#include "raylib.h"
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
term::HudState g_hudState;
std::atomic<bool> g_appRunning{true};
std::atomic<bool> g_scrollToBottom{true};
std::atomic<bool> g_fullscreenMode{true}; // Starts in fullscreen for SplashScreen

term::Color g_currentColor = term::Color::Default;
bool g_currentBold = false;
bool g_currentStrike = false;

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

void appendToBuffer(const std::string& raw) {
    std::lock_guard<std::mutex> lock(g_ioMutex);
    std::string chunk;

    auto flushChunk = [&]() {
        if (chunk.empty()) return;
        g_lines.back().spans.push_back({ chunk, g_currentColor, g_currentBold, g_currentStrike });
        chunk.clear();
    };

    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\033' && i + 1 < raw.size() && raw[i + 1] == '[') {
            flushChunk();

            // Handle clear-screen (\033[2J), clear-scrollback (\033[3J), and cursor-home (\033[H)
            if (raw.compare(i + 2, 2, "2J") == 0 || raw.compare(i + 2, 2, "3J") == 0) {
                g_lines.clear();
                g_lines.emplace_back();
                g_scrollToBottom = true;
                i += 3;
                continue;
            }
            if (raw[i + 2] == 'H') {
                i += 2;
                continue;
            }

            size_t end = raw.find('m', i + 2);
            if (end != std::string::npos) {
                applyAnsiCode(raw.substr(i + 2, end - (i + 2)));
                i = end;
                continue;
            }
        }
        if (raw[i] == '\n') {
            flushChunk();
            g_lines.emplace_back();
            if (g_lines.size() > 1500) {
                g_lines.erase(g_lines.begin());
            }
        } else {
            chunk += raw[i];
        }
    }
    flushChunk();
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
        case term::Color::Gray:    return { 130, 140, 150, 255 };
        default:                   return { 225, 230, 235, 255 };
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
    for (int cp = 32; cp <= 255; ++cp) codepoints.push_back(cp);        // ASCII + æøåÆØÅ
    for (int cp = 0x2500; cp <= 0x259F; ++cp) codepoints.push_back(cp); // Box Drawing + Block Elements
    codepoints.push_back(0x25CF); // ●
    codepoints.push_back(0x2190); // ←
    codepoints.push_back(0x2191); // ↑
    codepoints.push_back(0x2192); // →
    codepoints.push_back(0x2193); // ↓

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
            Font f = LoadFontEx(path, fontSize, codepoints.data(), static_cast<int>(codepoints.size()));
            if (f.texture.id != 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                return f;
            }
        }
    }

    return GetFontDefault();
}

void drawMinimapPanel(Font font, const term::HudState& hud, Rectangle box) {
    DrawRectangleRounded(box, 0.03f, 6, { 14, 21, 28, 255 });
    DrawRectangleLinesEx(box, 1.0f, { 43, 68, 79, 255 });
    DrawTextEx(font, hud.floorLabel.c_str(), { box.x + 12.0f, box.y + 8.0f }, 13.0f, 1.0f, { 76, 210, 205, 255 });

    const float cx = box.x + box.width * 0.5f;
    const float cy = box.y + box.height * 0.54f;
    const float cellW = 46.0f;
    const float cellH = 34.0f;

    BeginScissorMode(static_cast<int>(box.x + 4), static_cast<int>(box.y + 26),
                     static_cast<int>(box.width - 8), static_cast<int>(box.height - 30));

    // 1. Draw corridor/door lines
    for (const auto& node : hud.minimap) {
        float x1 = cx + node.gridX * cellW;
        float y1 = cy + node.gridY * cellH;
        for (const auto& edge : node.edges) {
            float x2 = cx + (node.gridX + edge.dx) * cellW;
            float y2 = cy + (node.gridY + edge.dy) * cellH;
            ::Color lineCol = edge.locked ? ::Color{ 230, 85, 85, 200 } : ::Color{ 65, 110, 120, 255 };
            DrawLineEx({ x1, y1 }, { x2, y2 }, 2.0f, lineCol);
        }
    }

    // 2. Draw room boxes
    for (const auto& node : hud.minimap) {
        float rx = cx + node.gridX * cellW - 14.0f;
        float ry = cy + node.gridY * cellH - 10.0f;
        Rectangle r = { rx, ry, 28.0f, 20.0f };

        ::Color fill = node.isCurrent ? ::Color{ 45, 130, 125, 255 } : ::Color{ 22, 34, 44, 255 };
        ::Color border = node.isCurrent ? ::Color{ 139, 232, 181, 255 } : ::Color{ 65, 110, 120, 255 };
        DrawRectangleRec(r, fill);
        DrawRectangleLinesEx(r, node.isCurrent ? 2.0f : 1.0f, border);

        if (node.hasMonster) {
            DrawTextEx(font, "!", { rx + 11.0f, ry + 2.0f }, 14.0f, 1.0f, { 245, 85, 85, 255 });
        } else if (node.hasNpc) {
            DrawTextEx(font, "@", { rx + 9.0f, ry + 2.0f }, 14.0f, 1.0f, { 95, 230, 125, 255 });
        } else if (node.hasItems) {
            DrawTextEx(font, "*", { rx + 10.0f, ry + 3.0f }, 14.0f, 1.0f, { 245, 210, 85, 255 });
        }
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
    const ::Color edge    = { 43, 68, 79, 255 };
    const ::Color accent  = { 76, 210, 205, 255 };
    const ::Color muted   = { 112, 137, 148, 255 };
    const ::Color bright  = { 224, 237, 239, 255 };

    DrawRectangleRounded(box, 0.025f, 6, panelBg);
    DrawRectangleLinesEx(box, 1.0f, edge);

    float x = box.x + 14.0f;
    float y = box.y + 12.0f;
    float innerW = box.width - 28.0f;

    // Header: Player name + Level
    std::string title = (hud.playerName.empty() ? "ANSATT" : hud.playerName)
                        + "  [LVL " + std::to_string(hud.level) + "]";
    DrawTextEx(font, title.c_str(), { x, y }, 15.0f, 1.0f, bright);
    y += 24.0f;

    // HP Bar
    float hpRatio = (hud.maxHp > 0) ? std::clamp(static_cast<float>(hud.hp) / hud.maxHp, 0.0f, 1.0f) : 0.0f;
    DrawRectangleRec({ x, y, innerW, 16.0f }, { 35, 18, 22, 255 });
    DrawRectangleRec({ x, y, innerW * hpRatio, 16.0f }, { 215, 70, 75, 255 });
    DrawRectangleLinesEx({ x, y, innerW, 16.0f }, 1.0f, { 110, 45, 50, 255 });
    std::string hpTxt = "HP " + std::to_string(hud.hp) + "/" + std::to_string(hud.maxHp);
    DrawTextEx(font, hpTxt.c_str(), { x + 6.0f, y + 1.0f }, 13.0f, 1.0f, bright);
    y += 22.0f;

    // Mana Bar
    float mpRatio = (hud.maxMana > 0) ? std::clamp(static_cast<float>(hud.mana) / hud.maxMana, 0.0f, 1.0f) : 0.0f;
    DrawRectangleRec({ x, y, innerW, 16.0f }, { 16, 26, 42, 255 });
    DrawRectangleRec({ x, y, innerW * mpRatio, 16.0f }, { 65, 145, 230, 255 });
    DrawRectangleLinesEx({ x, y, innerW, 16.0f }, 1.0f, { 45, 85, 130, 255 });
    std::string mpTxt = "MANA " + std::to_string(hud.mana) + "/" + std::to_string(hud.maxMana);
    DrawTextEx(font, mpTxt.c_str(), { x + 6.0f, y + 1.0f }, 13.0f, 1.0f, bright);
    y += 24.0f;

    // AC + Bandwidth
    std::string statLine = "AC: " + std::to_string(hud.ac) + "   |   " + hud.bandwidthText;
    DrawTextEx(font, statLine.c_str(), { x, y }, 13.0f, 1.0f, { 245, 210, 85, 255 });
    y += 20.0f;

    // Equipped weapon
    std::string wpnLine = "Våpen: " + hud.equippedWeapon;
    DrawTextEx(font, wpnLine.c_str(), { x, y }, 13.0f, 1.0f, { 95, 230, 125, 255 });
    y += 24.0f;

    DrawLineEx({ x, y }, { x + innerW, y }, 1.0f, edge);
    y += 8.0f;

    // Inventory list (clickable to inspect)
    DrawTextEx(font, "RYGGSEKK (KLIKK FOR Å SE)", { x, y }, 11.0f, 1.0f, muted);
    y += 18.0f;

    BeginScissorMode(static_cast<int>(box.x + 4), static_cast<int>(y),
                     static_cast<int>(box.width - 8), static_cast<int>(box.y + box.height - y - 6));

    if (hud.inventoryItems.empty()) {
        DrawTextEx(font, "(Tom)", { x, y }, 13.0f, 1.0f, muted);
    } else {
        for (const auto& itemName : hud.inventoryItems) {
            if (y > box.y + box.height - 18.0f) break;
            Rectangle rowRect = { x - 4.0f, y - 1.0f, innerW + 8.0f, 19.0f };
            bool hover = CheckCollisionPointRec(virtualMouse, rowRect);
            if (hover) {
                DrawRectangleRec(rowRect, { 28, 46, 56, 255 });
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    outClickedCommand = "se " + itemName;
                }
            }
            std::string rowText = "- " + itemName;
            DrawTextEx(font, rowText.c_str(), { x, y }, 13.0f, 1.0f, hover ? accent : bright);
            y += 20.0f;
        }
    }

    EndScissorMode();
}
#endif

} // namespace

namespace term {

void setFullscreenMode(bool enabled) {
    g_fullscreenMode = enabled;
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
    }
    appendToBuffer(text);
#else
    std::cout << "\033[H" << text << std::flush;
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
    g_scrollToBottom = true;
#else
    std::cout << "\033[2J\033[H" << std::flush;
#endif
}

void setQuickActions(const std::vector<std::string>& actions) {
    std::lock_guard<std::mutex> lock(g_ioMutex);
    g_quickActions = actions;
}

bool readLine(std::string& outLine) {
#ifdef USE_RAYLIB_GUI
    std::unique_lock<std::mutex> lock(g_ioMutex);
    g_inputCv.wait(lock, [] { return !g_inputQueue.empty() || !g_appRunning; });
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
    SetTargetFPS(60);

    Font monoFont = loadBestMonospaceFont(20);

    // Virtual CRT RenderTexture + optional GLSL CRT shader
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

    // Redirect std::cout before starting the game thread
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

        // Compute letterboxed virtual mouse coordinates so clicks work at any window size
        const float winW = static_cast<float>(GetScreenWidth());
        const float winH = static_cast<float>(GetScreenHeight());
        const float scale = std::min(winW / kVirtualW, winH / kVirtualH);
        const float offsetX = (winW - kVirtualW * scale) * 0.5f;
        const float offsetY = (winH - kVirtualH * scale) * 0.5f;
        Vector2 rawMouse = GetMousePosition();
        Vector2 virtualMouse = { (rawMouse.x - offsetX) / scale, (rawMouse.y - offsetY) / scale };

        // --- Keyboard text input (UTF-8 safe for æøå) ---
        int codepoint = GetCharPressed();
        while (codepoint > 0) {
            if (codepoint >= 32 && !fullscreen) {
                int byteCount = 0;
                const char* utf8 = CodepointToUTF8(codepoint, &byteCount);
                currentInput.append(utf8, byteCount);
            }
            codepoint = GetCharPressed();
        }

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

        if (!fullscreen) {
            // Backspace (UTF-8 aware)
            if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
                while (!currentInput.empty()) {
                    unsigned char last = static_cast<unsigned char>(currentInput.back());
                    currentInput.pop_back();
                    if ((last & 0xC0) != 0x80) break;
                }
            }

            // Command history (Up/Down arrows)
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

        if (!fullscreen && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) {
            submitCommand(currentInput);
            currentInput.clear();
        }

        const float lineHeight = 25.0f;
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && !fullscreen) {
            scrollOffsetY += wheel * lineHeight * 3.0f;
            if (scrollOffsetY > 0.0f) scrollOffsetY = 0.0f;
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
        const float fontSize   = 19.0f;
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

        // Main Transcript Panel (full width on Splash/Settings, left column in gameplay)
        const float outputTop    = screenY + 56.0f;
        const float outputBottom = fullscreen
            ? (screenY + screenH)
            : (screenY + screenH - bottomBarH - 8.0f);
        DrawRectangleRounded({ screenX, outputTop, mainW, outputBottom - outputTop }, 0.02f, 8, panel);
        DrawRectangleLinesEx({ screenX, outputTop, mainW, outputBottom - outputTop }, 1.0f, edge);

        BeginScissorMode(static_cast<int>(screenX + 8), static_cast<int>(outputTop + 6),
                         static_cast<int>(mainW - 16), static_cast<int>(outputBottom - outputTop - 12));
        {
            std::lock_guard<std::mutex> lock(g_ioMutex);
            float contentH = g_lines.size() * lineHeight;
            float viewH = outputBottom - outputTop - 12.0f;
            if (g_scrollToBottom || fullscreen) {
                scrollOffsetY = 0.0f;
                g_scrollToBottom = false;
            }
            float startY = fullscreen
                ? (outputTop + 26.0f)
                : (viewH - contentH + outputTop + 6.0f - scrollOffsetY);
            if (startY > outputTop + 6.0f && !fullscreen) startY = outputTop + 6.0f;

            for (size_t i = 0; i < g_lines.size(); ++i) {
                float y = startY + i * lineHeight;
                if (y + lineHeight < outputTop || y > outputBottom) continue;

                float x = margin;
                for (const auto& span : g_lines[i].spans) {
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

        if (!fullscreen) {
            // Bottom Command Dock (left)
            float barY = screenY + screenH - bottomBarH;
            DrawRectangleRounded({ screenX, barY, mainW, bottomBarH }, 0.04f, 8, panel);
            DrawRectangleLinesEx({ screenX, barY, mainW, bottomBarH }, 1.0f, edge);
            DrawTextEx(monoFont, "QUICK", { margin, barY + 12.0f }, 11.0f, 1.0f, muted);

            float btnX = margin + 52.0f;
            std::vector<std::string> actionsCopy;
            HudState hudCopy;
            {
                std::lock_guard<std::mutex> lock(g_ioMutex);
                actionsCopy = g_quickActions;
                hudCopy = g_hudState;
            }

            for (const auto& act : actionsCopy) {
                const float buttonWidth = std::max(72.0f, MeasureTextEx(monoFont, act.c_str(), 14.0f, 1.0f).x + 24.0f);
                Rectangle btnRect = { btnX, barY + 6.0f, buttonWidth, 28.0f };
                const bool hover = CheckCollisionPointRec(virtualMouse, btnRect);
                DrawRectangleRounded(btnRect, 0.35f, 8, hover ? ::Color{ 35, 69, 76, 255 } : panelRaised);
                DrawRectangleLinesEx(btnRect, 1.0f, hover ? accent : edge);
                DrawTextEx(monoFont, act.c_str(), { btnX + 12.0f, barY + 13.0f }, 14.0f, 1.0f, hover ? bright : accent);

                if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    submitCommand(act);
                }
                btnX += buttonWidth + 8.0f;
            }

            // Input prompt line
            DrawRectangleRounded({ margin, barY + 44.0f, 3.0f, 24.0f }, 0.5f, 4, accent);
            const std::string cursor = (static_cast<int>(GetTime() * 2.0) % 2 == 0) ? "_" : " ";
            const std::string promptLine = ">  " + currentInput + cursor;
            DrawTextEx(monoFont, promptLine.c_str(), { margin + 12.0f, barY + 46.0f },
                       fontSize, 1.0f, { 139, 232, 181, 255 });

            // Right Sidebar: Minimap (top) + Status/Inventory (bottom)
            const float minimapH = 240.0f;
            const float statusY  = screenY + minimapH + 10.0f;
            const float statusH  = screenH - minimapH - 10.0f;
            std::string clickedSidebarCmd;

            drawMinimapPanel(monoFont, hudCopy, { sidebarX, screenY, sidebarW, minimapH });
            drawStatusAndInventoryPanel(monoFont, hudCopy, { sidebarX, statusY, sidebarW, statusH },
                                        virtualMouse, clickedSidebarCmd);

            if (!clickedSidebarCmd.empty()) {
                submitCommand(clickedSidebarCmd);
            }
        }

        EndTextureMode();

        // ================= 2. PRESENT CRT GLASS + DIEGETIC BEZEL =================
        BeginDrawing();
        ClearBackground({ 8, 9, 12, 255 });

        if (crtShader.id > 0) {
            float t = static_cast<float>(GetTime());
            if (timeLoc != -1) SetShaderValue(crtShader, timeLoc, &t, SHADER_UNIFORM_FLOAT);
            int themeLoc = GetShaderLocation(crtShader, "themeMode");
            int curveLoc = GetShaderLocation(crtShader, "crtCurvature");
            int scanLoc  = GetShaderLocation(crtShader, "scanlineStrength");
            int themeVal = static_cast<int>(gSettings.theme);
            float curveVal = gSettings.crtCurvature;
            float scanVal  = gSettings.crtScanlines;

            if (themeLoc != -1) SetShaderValue(crtShader, themeLoc, &themeVal, SHADER_UNIFORM_INT);
            if (curveLoc != -1) SetShaderValue(crtShader, curveLoc, &curveVal, SHADER_UNIFORM_FLOAT);
            if (scanLoc  != -1) SetShaderValue(crtShader, scanLoc,  &scanVal,  SHADER_UNIFORM_FLOAT);
            BeginShaderMode(crtShader);
        }

        Rectangle srcRect = { 0.0f, 0.0f, kVirtualW, -kVirtualH };
        Rectangle dstRect = { offsetX, offsetY, kVirtualW * scale, kVirtualH * scale };
        DrawTexturePro(crtTarget.texture, srcRect, dstRect, { 0.0f, 0.0f }, 0.0f, ::Color{ 255, 255, 255, 255 });

        if (crtShader.id > 0) {
            EndShaderMode();
        }

        // Outer retro CRT monitor plastic frame
        const float b = bezel * scale;
        DrawRectangleLinesEx({ offsetX, offsetY, kVirtualW * scale, kVirtualH * scale }, b, { 34, 38, 44, 255 });
        DrawRectangleLinesEx({ offsetX + b - 3.0f, offsetY + b - 3.0f,
                               (kVirtualW - bezel * 2.0f) * scale + 6.0f,
                               (kVirtualH - bezel * 2.0f) * scale + 6.0f },
                             3.0f, { 18, 21, 25, 255 });

        // Monitor badge & green power LED on the bottom bezel
        DrawTextEx(monoFont, "MIMIR-TRON 9000 // CRT-14",
                   { offsetX + 34.0f * scale, offsetY + (kVirtualH - 19.0f) * scale },
                   12.0f * scale, 1.0f, { 130, 138, 145, 255 });
        DrawCircle(static_cast<int>(offsetX + (kVirtualW - 44.0f) * scale),
                   static_cast<int>(offsetY + (kVirtualH - 13.0f) * scale),
                   4.5f * scale, { 80, 235, 120, 255 });
        DrawRectangle(static_cast<int>(offsetX + (kVirtualW - 75.0f) * scale),
                      static_cast<int>(offsetY + (kVirtualH - 16.0f) * scale),
                      static_cast<int>(16.0f * scale),
                      static_cast<int>(6.0f * scale), { 55, 62, 70, 255 });

        EndDrawing();
    }

    shutdown();
    if (gameThread.joinable()) gameThread.join();
    if (crtShader.id > 0) UnloadShader(crtShader);
    UnloadRenderTexture(crtTarget);
    if (monoFont.texture.id != GetFontDefault().texture.id) UnloadFont(monoFont);
    CloseWindow();
    steam::shutdown();
    return 0;
#endif
}

} // namespace term
