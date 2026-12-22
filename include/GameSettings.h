#pragma once
#include <string>

enum class Language {
    Norwegian,
    English
};

enum class TerminalTheme {
    DefaultAnsi,
    CobolPhosphor,
    BlueScreen
};

enum class TextSpeed {
    Instant,
    Normal,
    Modem56k
};

enum class MimirMood {
    Standard,
    Friday1555,
    SynergyCoach
};

struct GameSettings {
    Language language = Language::Norwegian;
    TerminalTheme theme = TerminalTheme::DefaultAnsi;
    TextSpeed textSpeed = TextSpeed::Normal;
    MimirMood mimirMood = MimirMood::Standard;
    bool autosaveOnRoomChange = true;
    bool allowFridayDeploy = false;
    float crtCurvature = 1.0f;
    float crtScanlines = 1.0f;

    std::string getLanguageLabel() const;
    std::string getThemeLabel() const;
    std::string getSpeedLabel() const;
    std::string getMoodLabel() const;
    int getDelayMs() const;
    bool animateDiceRolls = true;
    bool soundEffects = true;
    bool typewriterSound = true;
};

void showSettingsMenu(GameSettings& settings);
extern GameSettings gSettings;
void saveSettings(const GameSettings& settings);
void loadSettings(GameSettings& settings);