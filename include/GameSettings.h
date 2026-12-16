#pragma once
#include <string>

enum class Language {
    Norwegian,
    English
};

enum class TerminalTheme {
    DefaultAnsi,
    CobolPhosphor, // Grønn tekst på svart bunn (Odd sin favoritt)
    BlueScreen     // BSOD-inspirasjon fra Sala Segfault
};

enum class TextSpeed {
    Instant,
    Normal,
    Modem56k       // Ekstra treg dialup-utskrift
};

enum class MimirMood {
    Standard,      // Passiv-aggressiv
    Friday1555,    // Maksimal apati / vil bare ta helg
    SynergyCoach   // Snakker som Erke-Fasilitatoren
};

struct GameSettings {
    Language language = Language::Norwegian;
    TerminalTheme theme = TerminalTheme::DefaultAnsi;
    TextSpeed textSpeed = TextSpeed::Normal;
    MimirMood mimirMood = MimirMood::Standard;
    bool autosaveOnRoomChange = true;
    bool allowFridayDeploy = false; // Humor-toggle!

    // Hjelpemetoder for pen visning i menyen
    std::string getLanguageLabel() const {
        return (language == Language::Norwegian) ? "Norsk (Bokmål)" : "English (WIP)";
    }

    std::string getThemeLabel() const {
        switch (theme) {
            case TerminalTheme::DefaultAnsi:   return "Standard Kontor-ANSI";
            case TerminalTheme::CobolPhosphor: return "1983 COBOL-fosfor (Grønn)";
            case TerminalTheme::BlueScreen:    return "Sala Segfault (BSOD-blå)";
        }
        return "Standard";
    }

    std::string getSpeedLabel() const {
        switch (textSpeed) {
            case TextSpeed::Instant:  return "Umiddelbar (0 ms)";
            case TextSpeed::Normal:   return "Normal (15 ms)";
            case TextSpeed::Modem56k: return "56k Modem (45 ms)";
        }
        return "Normal";
    }

    std::string getMoodLabel() const {
        switch (mimirMood) {
            case MimirMood::Standard:     return "Passiv-aggressiv (Standard)";
            case MimirMood::Friday1555:   return "Fredag kl. 15:55 (Apatisk)";
            case MimirMood::SynergyCoach: return "Synergi-konsulent (KPI-modus)";
        }
        return "Standard";
    }

    int getDelayMs() const {
        switch (textSpeed) {
            case TextSpeed::Instant:  return 0;
            case TextSpeed::Normal:   return 15;
            case TextSpeed::Modem56k: return 45;
        }
        return 15;
    }
};
