#pragma once
#include <string>
#include <vector>

namespace term {

    void showImageSplash(const std::string& imagePath, const std::string& caption, const std::string& promptText);


    enum class FlashColor {
        None,
        CritGold,   // Nat 20 / Big Crit
        DamageRed,  // Nat 1 / Heavy Hit
        HealGreen   // Optional for big heals
    };

    void triggerFlash(FlashColor color, float durationSec = 0.25f);

    enum class SoundCue {
        DiceTick,
        CritSuccess,
        CritFail,
        HeavyHit,
        PowerOn,
        PowerOff,
        TypeBlip
    };

    void playSound(SoundCue cue);
    void triggerShake(float intensity = 8.0f, float durationSec = 0.25f);
    void triggerPowerOff(float durationSec = 0.45f);

    void setSplashMusic(bool playing);

    struct MouseEvent {
        float x = -1.0f;
        float y = -1.0f;
        bool leftClicked = false;
        bool rightClicked = false;
    };

    MouseEvent pollMouse();
    void setHoverRect(float x, float y, float w, float h, bool active);

    enum class Color {
        Default,
        Cyan,
        Green,
        Yellow,
        Red,
        Magenta,
        Gray
    };

    struct RoomActionItem {
        std::string label;       // F.eks. "nord", "Kaffekopp", "Odd"
        std::string leftCmd;     // Kommando ved venstreklikk (f.eks. "gå nord", "ta Kaffekopp", "snakk Odd")
        std::string rightCmd;    // Kommando ved høyreklikk (f.eks. "se Kaffekopp")
        term::Color color = term::Color::Default;
    };

    struct MinimapNode {
        std::string id;
        std::string label;
        int gridX = 0;
        int gridY = 0;
        bool isCurrent = false;
        bool hasMonster = false;
        bool hasNpc = false;
        bool hasItems = false;

        struct Edge {
            int dx = 0;
            int dy = 0;
            bool locked = false;
        };
        std::vector<Edge> edges;
        std::string clickCmd;
        bool isLocked = false;
    };

    struct HudState {
        std::string playerName;
        int level = 1;
        int hp = 20;
        int maxHp = 20;
        int mana = 10;
        int maxMana = 10;
        int ac = 10;
        std::string bandwidthText = "0 kB";
        std::string floorLabel = "1. ETASJE // IT";
        std::string roomName;
        std::string equippedWeapon = "Ingen";
        std::vector<std::string> inventoryItems;
        std::vector<std::string> activeEffects;
        std::vector<MinimapNode> minimap;

        std::vector<RoomActionItem> roomEntities;
        std::vector<RoomActionItem> inventoryEntries;
        float ambientInstability = 0.0f; // 0.0 = stable, ~0.18 = subtle room flicker
    };

    // Lifecycle
    void init();
    void shutdown();

    // Output (thread-safe, parses existing ANSI color codes automatically)
    void print(const std::string& text);
    void println(const std::string& text = "");
    void clear();

    // Input (blocks worker thread until user submits a line or clicks a quick-button)
    bool readLine(std::string& outLine);

    // Non-blocking key poll for real-time minigames & arrow-key menus (returns 0 if none)
    char pollKey();

    // Replaces the last N lines of the terminal buffer (for in-place ASCII animations)
    void overwriteTail(int lineCount, const std::string& text);

    // Quick-action buttons rendered at the bottom of the raylib window
    void setQuickActions(const std::vector<std::string>& actions);
    std::vector<std::string> getQuickActions();

    // Updates the right-hand minimap & status/inventory sidebar
    void updateHud(const HudState& state);

    // Hides the right-hand HUD sidebar and bottom command dock (used on SplashScreen & Settings)
    void setFullscreenMode(bool enabled);

    // Runs the raylib render loop on the main thread (blocks until window closes)
    int runMainLoop(int (*gameEntry)(int, char**), int argc, char** argv);

    void triggerGlitch(float intensity = 0.65f, float durationSec = 1.4f);

} // namespace term
