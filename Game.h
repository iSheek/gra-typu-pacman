#pragma once

#include "raylib.h"
#include "PacMan.h"
#include "Ghost.h"
#include "Menu.h"
#include "Map.h"
#include <string>
#include <map>
#include <mutex>
#include <future>

class Game {
private:
    GameState currentState;

    std::map<std::string, Texture2D> Textures;

    PacMan pacman;
    std::string ghostColors[5] = { "", "green", "orange", "purple", "red" };
    std::map<std::string, Ghost> Ghosts;

    int menuIndex = 0;
    Menu menu;
    Map* map;
    bool running;
    bool hardMode = false;

    float animationTimer;
    float Timer = 0.0f;

    unsigned int Score = 0;

    std::string nickname;
    bool nicknameInputActive;

    std::vector<ScoreEntry> scores;

    std::mutex gameMutex;
    std::future<std::vector<ScoreEntry>> scoresFuture;
    bool scoresFutureReady;

public:
    Game();
    ~Game();

    void Run();
    void Initialize();
    void Update();
    void Render();
    void HandleMenuInput();
    void RenderMenu();
    void RenderGameplay();
    void HandleGameplayInput();
    void HandleEnemies(std::string ghostcolor);

    void RenderEnemies();
    void RenderPause();
};