#pragma once
#include "GameSettings.h"

enum class MenuChoice {
    NewGame,
    LoadGame,
    Settings,
    Quit
};

MenuChoice showSplashScreen(const GameSettings& settings);
