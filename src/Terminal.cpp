#include "Terminal.h"
#include "SteamIntegration.h"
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
    std::atomic<bool> g_appRunning{true};
    std::atomic<bool> g_scrollToBottom{true};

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
#endif

} // namespace

namespace term {

    char pollKey() {
#ifdef USE_RAYLIB_GUI
        std::lock_guard<std::mutex> lock(g_ioMutex);
        if (g_rawKeyQueue.empty()) return 0;
        char k = g_rawKeyQueue.front();
        g_rawKeyQueue.pop();
        return k;
#else
        return 0; // CLI path keeps existing getNonBlockingKey()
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
        // 1280x800 matches Steam Deck native resolution (16:10) and scales cleanly on desktop
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
        InitWindow(1280, 800, "MIMIR OS // Text Adventure");
        SetTargetFPS(60);

        // Load a crisp TTF font with Norwegian + ASCII codepoints (32..255 covers æøåÆØÅ)
        if (monoFont.texture.id == 0) {
            monoFont = GetFontDefault();
        }
        std::vector<int> codepoints;
        for (int cp = 32; cp <= 255; ++cp) codepoints.push_back(cp);        // ASCII + æøåÆØÅ
        for (int cp = 0x2500; cp <= 0x259F; ++cp) codepoints.push_back(cp); // Box Drawing + Block Elements
        codepoints.push_back(0x25CF); // ● (SYSTEM ONLINE dot)
        Font monoFont = LoadFontEx("assets/JetBrainsMono-Regular.ttf", 20, codepoints.data(), static_cast<int>(codepoints.size()));

        steam::init();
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
            const float screenW = static_cast<float>(GetScreenWidth());
            const float screenH = static_cast<float>(GetScreenHeight());
            const float fontSize = 20.0f;
            const float lineHeight = 25.0f;
            const float margin = 24.0f;
            const float bottomBarH = 92.0f;

            // --- Keyboard text input (UTF-8 safe for æøå) ---
            int codepoint = GetCharPressed();
            while (codepoint > 0) {
                if (codepoint >= 32) {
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
            if (IsKeyPressed(KEY_Q))      pushRawKey('q');
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) pushRawKey('\n');
            if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1))     pushRawKey('1');
            if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2))     pushRawKey('2');
            if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3))     pushRawKey('3');
            if (IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4))     pushRawKey('4');

            // Backspace (UTF-8 aware)
            if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
                while (!currentInput.empty()) {
                    unsigned char last = static_cast<unsigned char>(currentInput.back());
                    currentInput.pop_back();
                    if ((last & 0xC0) != 0x80) break; // Stop at start of UTF-8 character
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

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                submitCommand(currentInput);
                currentInput.clear();
            }
            // Mouse wheel scrollback
            float wheel = GetMouseWheelMove();
            if (wheel != 0.0f) {
                scrollOffsetY += wheel * lineHeight * 3.0f;
                if (scrollOffsetY > 0.0f) scrollOffsetY = 0.0f;
            }
            // --- Render ---
            BeginDrawing();
            // MIMIR // A quiet, high-contrast command environment.
            const ::Color bg          = { 10, 14, 20, 255 };
            const ::Color panel       = { 16, 23, 31, 255 };
            const ::Color panelRaised = { 22, 32, 42, 255 };
            const ::Color edge        = { 43, 68, 79, 255 };
            const ::Color accent      = { 76, 210, 205, 255 };
            const ::Color muted       = { 112, 137, 148, 255 };
            const ::Color bright      = { 224, 237, 239, 255 };
            ClearBackground(bg);
            DrawRectangleLinesEx({ 8, 8, screenW - 16, screenH - 16 }, 1.0f, edge);
            // Header / application identity.
            DrawRectangle(9, 9, static_cast(screenW - 18), 52, panel);
            DrawRectangle(9, 59, static_cast(screenW - 18), 1, edge);
            DrawCircle(30, 35, 5, accent);
            DrawCircleLines(30, 35, 9, { 55, 115, 120, 255 });
            DrawTextEx(monoFont, "MIMIR", { 49, 20 }, 19.0f, 1.0f, bright);
            DrawTextEx(monoFont, "OS  /  TEXT ADVENTURE", { 124, 24 }, 12.0f, 1.0f, muted);
            const char* liveLabel = g_appRunning ? "●  SYSTEM ONLINE" : "●  SESSION ENDED";
            Vector2 liveSize = MeasureTextEx(monoFont, liveLabel, 12.0f, 1.0f);
            DrawTextEx(monoFont, liveLabel, { screenW - margin - liveSize.x, 25 },
            12.0f, 1.0f, g_appRunning ? accent : muted);
            // Output surface.
            const float outputTop = 76.0f;
            const float outputBottom = screenH - bottomBarH - 12.0f;
            DrawRectangleRounded({ margin - 8.0f, outputTop - 8.0f,
                screenW - margin * 2.0f + 16.0f,
                outputBottom - outputTop + 16.0f }, 0.025f, 8, panel);
            DrawRectangleLinesEx({ margin - 8.0f, outputTop - 8.0f,
                screenW - margin * 2.0f + 16.0f,
                outputBottom - outputTop + 16.0f }, 1.0f, edge);
            // Terminal output area
            BeginScissorMode(static_cast(margin), static_cast(outputTop),
            static_cast(screenW - margin * 2),
            static_cast(outputBottom - outputTop));
            {
                std::lock_guard<std::mutex> lock(g_ioMutex);
                float contentH = g_lines.size() * lineHeight;
                float viewH = outputBottom - outputTop;
                if (g_scrollToBottom) {
                    scrollOffsetY = 0.0f;
                    g_scrollToBottom = false;
                }
                float startY = viewH - contentH + outputTop - scrollOffsetY;
                if (startY > outputTop) startY = outputTop;
                for (size_t i = 0; i < g_lines.size(); ++i) {
                    float y = startY + i * lineHeight;
                    if (y + lineHeight < 0 || y > screenH) continue;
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
            // Command dock: visually separated from the scrolling transcript.
            float barY = screenH - bottomBarH;
            DrawRectangle(9, static_cast(barY - 5.0f), static_cast(screenW - 18),
            static_cast(bottomBarH + 4.0f), panel);
            DrawLineEx({ margin, barY }, { screenW - margin, barY }, 1.0f, edge);
            DrawTextEx(monoFont, "QUICK COMMANDS", { margin, barY + 9.0f },
            10.0f, 1.0f, muted);
            // Quick-action pills (mouse, keyboard and Steam Deck friendly).
            float btnX = margin + 112.0f;
            std::vector<std::string> actionsCopy;
            {
                std::lock_guard<std::mutex> lock(g_ioMutex);
                actionsCopy = g_quickActions;
            }
            for (const auto& act : actionsCopy) {
                const float buttonWidth = std::max(
                82.0f, MeasureTextEx(monoFont, act.c_str(), 14.0f, 1.0f).x + 30.0f);
                Rectangle btnRect = { btnX, barY + 7.0f, buttonWidth, 29.0f };
                const bool hover = CheckCollisionPointRec(GetMousePosition(), btnRect);
                const ::Color buttonFill = hover ? ::Color{ 35, 69, 76, 255 } : panelRaised;
                DrawRectangleRounded(btnRect, 0.35f, 8, buttonFill);
                DrawRectangleLinesEx(btnRect, 1.0f, hover ? accent : edge);
                DrawTextEx(monoFont, act.c_str(), { btnX + 13.0f, barY + 14.0f },
                14.0f, 1.0f, hover ? bright : accent);
                if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    submitCommand(act);
                }
                btnX += buttonWidth + 9.0f;
            }
            // Input prompt with a subtle focus rail and blinking caret.
            DrawRectangleRounded({ margin, barY + 44.0f, 3.0f, 24.0f }, 0.5f, 4, accent);
            const std::string cursor =
            (static_cast(GetTime() * 2.0) % 2 == 0) ? "_" : " ";
            const std::string promptLine = ">  " + currentInput + cursor;
            DrawTextEx(monoFont, promptLine.c_str(), { margin + 13.0f, barY + 46.0f },
            fontSize, 1.0f, { 139, 232, 181, 255 });
            const char* hint = "ENTER  SEND     UP/DOWN  HISTORY     SCROLL  OUTPUT";
            const Vector2 hintSize = MeasureTextEx(monoFont, hint, 9.0f, 1.0f);
            DrawTextEx(monoFont, hint,
            { screenW - margin - hintSize.x, barY + 53.0f },
            9.0f, 1.0f, muted);
            EndDrawing();
        }
        shutdown();
        if (gameThread.joinable()) {
            gameThread.join();
        }
        if (monoFont.texture.id != GetFontDefault().texture.id) {
            UnloadFont(monoFont);
        }
        CloseWindow();
        steam::shutdown();
        return 0;
#endif
    }
} // namespace term
