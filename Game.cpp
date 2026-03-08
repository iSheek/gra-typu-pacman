#include <iostream>
#include <tuple>
#include <algorithm>
#include <regex>
#include <fstream>
#include <vector>
#include <thread>
#include <mutex>
#include <random> 
#include <future> 
#include "Game.h"
#include "raylib.h"
#include "Other.h"
#include "Character.h"
#include "PacMan.h"
#include <filesystem>

Game::Game() : menu(), map(nullptr), pacman(1, 1, 1.0f), currentState(GameState::MENU), running(true), menuIndex(0), nickname(""), nicknameInputActive(false), hardMode(false), animationTimer(0.0f), Timer(0.0f), Score(0), scoresFutureReady(false) {
    Initialize();
    if (currentState == GameState::GAME_OVER || currentState == GameState::GAME_EXIT) {
        currentState = GameState::MENU;
        Timer = 0.0f;
        Score = 0;
        if (map) {
            delete map;
            map = nullptr;
        }
        Ghosts.clear();
        nickname.clear();
        nicknameInputActive = false;
    }
}

Game::~Game() {
    if (map) {
        delete map;
    }
    for (auto& pair : Textures) {
        UnloadTexture(pair.second);
    }
    CloseWindow();
}

void Game::Initialize() {
    InitWindow(SCREENWIDTH, SCREENHEIGHT, "Pac-Man");
    SetTargetFPS(60);

    std::filesystem::path texturePath = std::filesystem::current_path() / "Textures";
    std::filesystem::path logoPath = texturePath / "Logo.png";
    if (!std::filesystem::exists(logoPath)) {
        std::cerr << "Error: Logo.png not found in Textures folder!" << std::endl;
        CloseWindow();
        exit(1);
    }
    Textures.emplace("menuBackground", LoadTexture(logoPath.string().c_str()));

    std::filesystem::path spritesPath = std::filesystem::current_path() / "Sprites";
    for (const auto& dirEntry : std::filesystem::directory_iterator(spritesPath)) {
        if (!dirEntry.is_directory()) {
            std::cerr << "Error! Sprites folder doesn't exist" << std::endl;
            exit(1);
        }

        for (const auto& fileEntry : std::filesystem::directory_iterator(dirEntry.path())) {
            if (!fileEntry.is_regular_file()) {
                std::cerr << "Error with Sprites file" << std::endl;
                exit(1);
            }
            std::string filePath = fileEntry.path().string();
            std::string fileName = fileEntry.path().filename().stem().string();
            std::string extension = fileEntry.path().extension().string();

            if (extension == ".png" || extension == ".jpg") {
                Texture2D texture = LoadTexture(filePath.c_str());
                if (texture.id > 0) {
                    Textures[fileName] = texture;
                    std::cout << "Loaded texture: " << fileName << std::endl;
                }
                else {
                    std::cerr << "Error in loading Texture in: " << filePath << std::endl;
                    exit(1);
                }
            }
        }
    }
}

void Game::Run() {
    menu.UpdateMenu(menuIndex);
    while (running && !WindowShouldClose()) {
        Update();
        Render();
    }
}

void Game::Update() {
    switch (currentState) {
    case GameState::MENU:
        HandleMenuInput();
        break;
    case GameState::GAMEPLAY: {
        Timer += GetFrameTime();
        if (pacman.GetCanEat()) {
            pacman.SetPowerPelletTimer(pacman.GetPowerPelletTimer() + GetFrameTime());
            if (pacman.GetPowerPelletTimer() >= 10.0f) {
                pacman.SetCanEat(false);
                pacman.SetPowerPelletTimer(0.0f);
            }
        }
        if (hardMode && Timer >= HARDMODETIMELIMIT) {
            std::lock_guard<std::mutex> lock(gameMutex);
            if (currentState != GameState::GAME_OVER) {
                currentState = GameState::GAME_OVER;
            }
            break;
        }
        if (IsKeyPressed(KEY_BACKSPACE)) {
            currentState = GameState::PAUSE;
        }
        HandleGameplayInput();
        {
            std::vector<std::thread> threads;
            for (size_t i = 1; i < 5; i++) {
                threads.emplace_back(&Game::HandleEnemies, this, ghostColors[i]);
            }
            for (auto& t : threads) {
                t.join();
            }
        }
        break;
    }
    case GameState::PAUSE:
        if (IsKeyPressed(KEY_C)) {
            currentState = GameState::GAMEPLAY;
        }
        else if (IsKeyPressed(KEY_M)) {
            currentState = GameState::MENU;
            Timer = 0.0f;
            Score = 0;
            if (map) {
                delete map;
                map = nullptr;
            }
            Ghosts.clear();
            nickname.clear();
            nicknameInputActive = false;
        }
        break;
    case GameState::SCORES:
        if (IsKeyPressed(KEY_BACKSPACE)) {
            currentState = GameState::MENU;
            menuIndex = 0;
            menu.UpdateMenu(menuIndex);
            Timer = 0.0f;
            Score = 0;
            if (map) {
                delete map;
                map = nullptr;
            }
            Ghosts.clear();
            nickname.clear();
            nicknameInputActive = false;
        }
        break;
    case GameState::GAME_OVER:
        if (IsKeyPressed(KEY_ENTER)) {
            currentState = GameState::MENU;
            menuIndex = 0;
            menu.UpdateMenu(menuIndex);
            Timer = 0.0f;
            Score = 0;
            if (map) {
                delete map;
                map = nullptr;
            }
            Ghosts.clear();
            nickname.clear();
            nicknameInputActive = false;
        }
        else if (IsKeyPressed(KEY_ESCAPE)) {
            currentState = GameState::GAME_EXIT;
        }
        break;
    case GameState::WIN:
        HandleMenuInput();
        break;
    case GameState::GAME_EXIT:
        running = false;
        break;
    }
    if (currentState == GameState::GAMEPLAY) {
        animationTimer += GetFrameTime();
        if (animationTimer >= 0.3f) animationTimer -= 0.3f;
    }
}

void Game::HandleMenuInput() {
    if (currentState == GameState::WIN) {
        if (nicknameInputActive) {
            int key = GetCharPressed();
            while (key > 0) {
                if (nickname.length() < 10 && ((key >= 48 && key <= 57) || (key >= 65 && key <= 90) || (key >= 97 && key <= 122))) {
                    nickname += static_cast<char>(key);
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !nickname.empty()) {
                nickname.pop_back();
            }
            if (IsKeyPressed(KEY_ENTER)) {
                std::regex nicknameRegex("^[a-zA-Z0-9]{1,10}$");
                if (std::regex_match(nickname, nicknameRegex)) {
                    std::filesystem::path scoresPath = std::filesystem::current_path() / "Scores";
                    if (!std::filesystem::exists(scoresPath)) {
                        std::filesystem::create_directory(scoresPath);
                    }
                    std::vector<std::string> scores;
                    std::ifstream inFile(scoresPath / "scores.txt");
                    std::string line;
                    while (std::getline(inFile, line)) {
                        scores.push_back(line);
                    }
                    inFile.close();

                    scores.push_back(nickname + "," + std::to_string(Score) + "," + std::to_string(static_cast<int>(Timer)));
                    if (scores.size() > 10) {
                        scores.erase(scores.begin());
                    }

                    std::ofstream outFile(scoresPath / "scores.txt");
                    if (outFile.is_open()) {
                        for (const auto& score : scores) {
                            outFile << score << "\n";
                        }
                        outFile.close();
                    }
                    else {
                        std::cerr << "Error: Could not open scores.txt for writing" << std::endl;
                        exit(1);
                    }
                    nickname.clear();
                    nicknameInputActive = false;
                    currentState = GameState::MENU;
                    menuIndex = 0;
                    menu.UpdateMenu(menuIndex);
                    Timer = 0.0f;
                    Score = 0;
                    if (map) {
                        delete map;
                        map = nullptr;
                    }
                    Ghosts.clear();
                }
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                nickname.clear();
                nicknameInputActive = false;
                currentState = GameState::MENU;
                menuIndex = 0;
                menu.UpdateMenu(menuIndex);
                Timer = 0.0f;
                Score = 0;
                if (map) {
                    delete map;
                    map = nullptr;
                }
                Ghosts.clear();
            }
        }
        else {
            if (IsKeyPressed(KEY_Y)) {
                nicknameInputActive = true;
                nickname.clear();
            }
            else if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE)) {
                currentState = GameState::MENU;
                menuIndex = 0;
                menu.UpdateMenu(menuIndex);
                Timer = 0.0f;
                Score = 0;
                if (map) {
                    delete map;
                    map = nullptr;
                }
                Ghosts.clear();
            }
        }
        return;
    }

    int currentIndex = static_cast<int>(menu.GetSelectedOption());

    switch (currentIndex) {
    case 0:
    case 4:
        if (IsKeyPressed(KEY_RIGHT)) {
            currentIndex = 1;
        }
        else if (IsKeyPressed(KEY_DOWN)) {
            currentIndex = 2;
        }
        break;
    case 1:
        if (IsKeyPressed(KEY_LEFT)) {
            currentIndex = 0;
        }
        else if (IsKeyPressed(KEY_DOWN)) {
            currentIndex = 3;
        }
        break;
    case 2:
        if (IsKeyPressed(KEY_RIGHT)) {
            currentIndex = 3;
        }
        else if (IsKeyPressed(KEY_UP)) {
            currentIndex = 0;
        }
        break;
    case 3:
        if (IsKeyPressed(KEY_LEFT)) {
            currentIndex = 2;
        }
        else if (IsKeyPressed(KEY_UP)) {
            currentIndex = 1;
        }
        break;
    default:
        break;
    }
    menu.UpdateMenu(currentIndex);

    if (IsKeyPressed(KEY_ENTER)) {
        Ghost ghost(1, 1, 1.0f);
        switch (menu.GetSelectedOption()) {
        case MenuOption::START_EASY:
            if (map) delete map;
            map = new Map("easy");
            pacman.SetPosition(std::get<0>(map->GetPacManPos()), std::get<1>(map->GetPacManPos()));
            pacman.SetRenderX(TILESIZE * std::get<0>(map->GetPacManPos()));
            pacman.SetRenderY(TILESIZE * std::get<1>(map->GetPacManPos()));
            pacman.SetCanEat(false);
            pacman.SetPowerPelletTimer(0.0f);
            pacman.SetDesiredDirection(Direction::NONED);
            pacman.ChangeDirection(Direction::NONED);
            Ghosts.clear();

            ghost.SetPosition(std::get<0>(map->GetGreenGhostPos()), std::get<1>(map->GetGreenGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetGreenGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetGreenGhostPos()));
            ghost.SetDirectionCooldown(1.0f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("green", ghost);

            ghost.SetPosition(std::get<0>(map->GetOrangeGhostPos()), std::get<1>(map->GetOrangeGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetOrangeGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetOrangeGhostPos()));
            ghost.SetDirectionCooldown(0.8f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("orange", ghost);

            ghost.SetPosition(std::get<0>(map->GetPurpleGhostPos()), std::get<1>(map->GetPurpleGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetPurpleGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetPurpleGhostPos()));
            ghost.SetDirectionCooldown(1.2f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("purple", ghost);

            ghost.SetPosition(std::get<0>(map->GetRedGhostPos()), std::get<1>(map->GetRedGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetRedGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetRedGhostPos()));
            ghost.SetDirectionCooldown(0.9f);
            ghost.SetInSpawn(false);
            Ghosts.emplace("red", ghost);

            Timer = 0.0f;
            Score = 0;
            hardMode = false;
            currentState = GameState::GAMEPLAY;
            break;
        case MenuOption::START_HARD:
            if (map) delete map;
            map = new Map("hard");
            pacman.SetPosition(std::get<0>(map->GetPacManPos()), std::get<1>(map->GetPacManPos()));
            pacman.SetRenderX(TILESIZE * std::get<0>(map->GetPacManPos()));
            pacman.SetRenderY(TILESIZE * std::get<1>(map->GetPacManPos()));
            pacman.SetCanEat(false);
            pacman.SetPowerPelletTimer(0.0f);
            pacman.SetDesiredDirection(Direction::NONED);
            pacman.ChangeDirection(Direction::NONED);

            Ghosts.clear();
            ghost.SetSpeed(1.2f);
            ghost.SetPosition(std::get<0>(map->GetGreenGhostPos()), std::get<1>(map->GetGreenGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetGreenGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetGreenGhostPos()));
            ghost.SetDirectionCooldown(1.0f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("green", ghost);

            ghost.SetPosition(std::get<0>(map->GetOrangeGhostPos()), std::get<1>(map->GetOrangeGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetOrangeGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetOrangeGhostPos()));
            ghost.SetDirectionCooldown(0.8f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("orange", ghost);

            ghost.SetPosition(std::get<0>(map->GetPurpleGhostPos()), std::get<1>(map->GetPurpleGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetPurpleGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetPurpleGhostPos()));
            ghost.SetDirectionCooldown(1.2f);
            ghost.SetInSpawn(true);
            Ghosts.emplace("purple", ghost);

            ghost.SetPosition(std::get<0>(map->GetRedGhostPos()), std::get<1>(map->GetRedGhostPos()));
            ghost.SetRenderX(TILESIZE * std::get<0>(map->GetRedGhostPos()));
            ghost.SetRenderY(TILESIZE * std::get<1>(map->GetRedGhostPos()));
            ghost.SetDirectionCooldown(0.9f);
            ghost.SetInSpawn(false);
            Ghosts.emplace("red", ghost);

            Timer = 0.0f;
            Score = 0;
            hardMode = true;
            currentState = GameState::GAMEPLAY;
            break;
        case MenuOption::SHOW_SCORES:
            currentState = GameState::SCORES;
            scoresFuture = std::async(std::launch::async, [this]() {
                std::vector<ScoreEntry> tempScores;
                std::ifstream inFile("Scores/scores.txt");
                std::string line;
                while (std::getline(inFile, line)) {
                    std::stringstream ss(line);
                    std::string nickname;
                    int score, time;
                    std::getline(ss, nickname, ',');
                    ss >> score;
                    ss.ignore(1);
                    ss >> time;
                    tempScores.push_back({ nickname, score, time });
                }
                inFile.close();
                std::sort(tempScores.begin(), tempScores.end());
                return tempScores;
                });
            scoresFutureReady = false;
            break;
        case MenuOption::EXIT:
            currentState = GameState::GAME_EXIT;
            break;
        default:
            break;
        }
    }
}

void Game::HandleGameplayInput() {
    Direction trydirection = pacman.GetDesiredDirection();
    bool desiredDirectionWorked = false;

    if (IsKeyPressed(KEY_UP) || IsKeyDown(KEY_UP)) trydirection = Direction::UP;
    else if (IsKeyPressed(KEY_LEFT) || IsKeyDown(KEY_LEFT)) trydirection = Direction::LEFT;
    else if (IsKeyPressed(KEY_RIGHT) || IsKeyDown(KEY_RIGHT)) trydirection = Direction::RIGHT;
    else if (IsKeyPressed(KEY_DOWN) || IsKeyDown(KEY_DOWN)) trydirection = Direction::DOWN;

    pacman.SetDesiredDirection(trydirection);

    switch (trydirection) {
    case Direction::UP:
        if (!(map->GetTile(pacman.GetXPosition(), pacman.GetYPosition() - 1) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
            desiredDirectionWorked = true;
        }
        break;
    case Direction::DOWN:
        if (!(map->GetTile(pacman.GetXPosition(), pacman.GetYPosition() + 1) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
            desiredDirectionWorked = true;
        }
        break;
    case Direction::LEFT:
        if (!(map->GetTile(pacman.GetXPosition() - 1, pacman.GetYPosition()) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
            desiredDirectionWorked = true;
        }
        break;
    case Direction::RIGHT:
        if (!(map->GetTile(pacman.GetXPosition() + 1, pacman.GetYPosition()) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
            desiredDirectionWorked = true;
        }
        break;
    default:
    case Direction::NONED:
        break;
    }

    if (desiredDirectionWorked) {
        pacman.HandleSpecialBehavior(map, Score, currentState); 
        return;
    }

    trydirection = pacman.GetDirection();

    switch (trydirection) {
    case Direction::UP:
        if (!(map->GetTile(pacman.GetXPosition(), pacman.GetYPosition() - 1) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
        }
        break;
    case Direction::DOWN:
        if (!(map->GetTile(pacman.GetXPosition(), pacman.GetYPosition() + 1) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
        }
        break;
    case Direction::LEFT:
        if (!(map->GetTile(pacman.GetXPosition() - 1, pacman.GetYPosition()) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
        }
        break;
    case Direction::RIGHT:
        if (!(map->GetTile(pacman.GetXPosition() + 1, pacman.GetYPosition()) == WALLTILE)) {
            pacman.ChangeDirection(trydirection);
            pacman.UpdatePos();
        }
        break;
    default:
        break;
    }

    pacman.HandleSpecialBehavior(map, Score, currentState); 
}

void Game::Render() {
    BeginDrawing();
    ClearBackground(BLACK);

    switch (currentState) {
    case GameState::MENU:
        RenderMenu();
        break;
    case GameState::GAMEPLAY:
        RenderGameplay();
        break;
    case GameState::PAUSE:
        RenderPause();
        break;
    case GameState::SCORES: {
        if (!scoresFutureReady && scoresFuture.valid()) {
            scores = scoresFuture.get();
            scoresFutureReady = true;
        }
        int y = 100;
        if (scores.empty()) {
            DrawText("No scores available", SCREENWIDTH / 2 - MeasureText("No scores available", 20) / 2, y, 20, WHITE);
        }
        else {
            DrawText("Nickname", SCREENWIDTH / 2 - 200, y, 20, YELLOW);
            DrawText("Score", SCREENWIDTH / 2 - 50, y, 20, YELLOW);
            DrawText("Time", SCREENWIDTH / 2 + 100, y, 20, YELLOW);
            y += 30;
            for (const auto& entry : scores) {
                DrawText(entry.nickname.c_str(), SCREENWIDTH / 2 - 200, y, 20, WHITE);
                DrawText(TextFormat("%d", entry.score), SCREENWIDTH / 2 - 50, y, 20, WHITE);
                DrawText(TextFormat("%d s", entry.time), SCREENWIDTH / 2 + 100, y, 20, WHITE);
                y += 30;
            }
        }
        DrawText("Press BACKSPACE to return to menu", SCREENWIDTH / 2 - MeasureText("Press BACKSPACE to return to menu", 20) / 2, y + 30, 20, WHITE);
        break;
    }
    case GameState::GAME_OVER:
        DrawText("GAME OVER", SCREENWIDTH / 2 - MeasureText("GAME OVER", 40) / 2, SCREENHEIGHT / 2, 40, RED);
        DrawText("Press ENTER to return to menu, ESC to exit", SCREENWIDTH / 2 - MeasureText("Press ENTER to return to menu, ESC to exit", 20) / 2, SCREENHEIGHT / 2 + 50, 20, WHITE);
        break;
    case GameState::WIN:
        DrawText("YOU WIN!", SCREENWIDTH / 2 - MeasureText("YOU WIN!", 40) / 2, SCREENHEIGHT / 2 - 50, 40, GREEN);
        if (nicknameInputActive) {
            std::string prompt = "Enter nickname (letters/digits, max 10): " + nickname;
            DrawText(prompt.c_str(), SCREENWIDTH / 2 - MeasureText(prompt.c_str(), 20) / 2, SCREENHEIGHT / 2, 20, WHITE);
            std::regex nicknameRegex("^[a-zA-Z0-9]{1,10}$");
            if (!nickname.empty()) {
                const char* status = std::regex_match(nickname, nicknameRegex) ? "Valid" : "Invalid (no spaces, letters/digits only)";
                DrawText(status, SCREENWIDTH / 2 - MeasureText(status, 20) / 2, SCREENHEIGHT / 2 + 30, 20, std::regex_match(nickname, nicknameRegex) ? GREEN : RED);
            }
            DrawText("Press ENTER to save, ESC to exit", SCREENWIDTH / 2 - MeasureText("Press ENTER to save, ESC to exit", 20) / 2, SCREENHEIGHT / 2 + 60, 20, WHITE);
        }
        else {
            DrawText("Save score? (Y/N, ESC to exit)", SCREENWIDTH / 2 - MeasureText("Save score? (Y/N, ESC to exit)", 20) / 2, SCREENHEIGHT / 2, 20, WHITE);
        }
        break;
    case GameState::GAME_EXIT:
        break;
    }

    EndDrawing();
}

void Game::RenderMenu() {
    const char* options[] = { "Easy", "Hard", "Scores", "Exit" };
    int selected = static_cast<int>(menu.GetSelectedOption());

    DrawTexturePro(
        Textures["menuBackground"],
        { 0, 0, (float)Textures["menuBackground"].width, (float)Textures["menuBackground"].height },
        { 0, 0, (float)SCREENWIDTH, (float)SCREENHEIGHT },
        { 0, 0 },
        0.0f,
        WHITE
    );

    int StartingX = SCREENWIDTH * 0.2875;
    int StartingXOffset = SCREENWIDTH * 0.25;
    int StartingY = SCREENHEIGHT * 0.75;
    int StartingYOffset = SCREENHEIGHT * 0.1167;
    int StartingFontSize = SCREENHEIGHT * 0.0833;
    int SmallFontSize = SCREENHEIGHT * 0.0417;

    DrawText(options[0], StartingX, StartingY, StartingFontSize, (0 == selected) ? YELLOW : WHITE);
    DrawText(options[1], StartingX + StartingXOffset, StartingY, StartingFontSize, (1 == selected) ? YELLOW : WHITE);
    DrawText(options[2], StartingX, StartingY + StartingYOffset, SmallFontSize, (2 == selected) ? YELLOW : WHITE);
    DrawText(options[3], StartingX + StartingXOffset, StartingY + StartingYOffset, SmallFontSize, (3 == selected) ? YELLOW : WHITE);
}

void Game::RenderPause() {
    int centerX = SCREENWIDTH / 2;
    int centerY = SCREENHEIGHT / 2;
    int fontSize = 40;

    DrawText("PAUSED", centerX - MeasureText("PAUSED", fontSize) / 2, centerY - 50, fontSize, YELLOW);
    DrawText("Press C to Continue", centerX - MeasureText("Press C to Continue", 20) / 2, centerY + 20, 20, WHITE);
    DrawText("Press M to Exit to Menu", centerX - MeasureText("Press M to Exit to Menu", 20) / 2, centerY + 50, 20, WHITE);
}

void Game::HandleEnemies(std::string ghostcolor) {
    {
        std::lock_guard<std::mutex> lock(gameMutex);
        if (currentState == GameState::GAME_OVER) return;
    }

    Ghost& ghost = Ghosts[ghostcolor];

    bool justEaten = false;

    size_t ghostX = ghost.GetXPosition();
    size_t ghostY = ghost.GetYPosition();
    size_t pacmanX = pacman.GetXPosition();
    size_t pacmanY = pacman.GetYPosition();

    size_t spawnX, spawnY;
    if (ghostcolor == "green") {
        spawnX = std::get<0>(map->GetGreenGhostPos());
        spawnY = std::get<1>(map->GetGreenGhostPos());
    }
    else if (ghostcolor == "orange") {
        spawnX = std::get<0>(map->GetOrangeGhostPos());
        spawnY = std::get<1>(map->GetOrangeGhostPos());
    }
    else if (ghostcolor == "purple") {
        spawnX = std::get<0>(map->GetPurpleGhostPos());
        spawnY = std::get<1>(map->GetPurpleGhostPos());
    }
    else if (ghostcolor == "red") {
        spawnX = std::get<0>(map->GetRedGhostPos());
        spawnY = std::get<1>(map->GetRedGhostPos());
    }

    switch (pacman.GetDirection()) {
    case Direction::DOWN:
        if (pacmanX == ghostX && pacmanY + 1 == ghostY) {
            if (pacman.GetCanEat()) justEaten = true;
        }
        break;
    case Direction::UP:
        if (pacmanX == ghostX && pacmanY - 1 == ghostY) {
            if (pacman.GetCanEat()) justEaten = true;
        }
        break;
    case Direction::LEFT:
        if (pacmanX - 1 == ghostX && pacmanY == ghostY) {
            if (pacman.GetCanEat()) justEaten = true;
        }
        break;
    case Direction::RIGHT:
        if (pacmanX + 1 == ghostX && pacmanY == ghostY) {
            if (pacman.GetCanEat()) justEaten = true;
        }
        break;
    default:
        break;
    }
    if (justEaten) {
        ghost.SetPosition(spawnX, spawnY);
        ghost.SetRenderX(TILESIZE * spawnX);
        ghost.SetRenderY(TILESIZE * spawnY);
        ghost.SetInSpawn(true);
        ghost.ChangeDirection(Direction::NONED);
        ghost.ResetDirectionTimer();
        ghost.SetNextWantedDirection(Direction::NONED);
        Ghosts[ghostcolor] = ghost;
        Score += 1000;
    }

    if (ghostX == pacmanX && ghostY == pacmanY) {
        if (pacman.GetCanEat()) {
            ghost.SetPosition(spawnX, spawnY);
            ghost.SetRenderX(TILESIZE * spawnX);
            ghost.SetRenderY(TILESIZE * spawnY);
            ghost.SetInSpawn(true);
            ghost.ChangeDirection(Direction::NONED);
            ghost.ResetDirectionTimer();
            ghost.SetNextWantedDirection(Direction::NONED);
            ghost.HandleSpecialBehavior(map, Score, currentState);
            justEaten = true;
            Ghosts[ghostcolor] = ghost;
            Score += 1000;


        }
        else {
            std::lock_guard<std::mutex> lock(gameMutex);
            if (currentState != GameState::GAME_OVER) {
                currentState = GameState::GAME_OVER;
            }
            return;
        }
    }

    if (justEaten) return;

    if (Timer < 3.0f) {
        ghost.ChangeDirection(Direction::NONED);
        Ghosts[ghostcolor] = ghost;
        return;
    }

    size_t exitX = std::get<0>(map->GetExitPos());
    size_t exitY = std::get<1>(map->GetExitPos());

    ghost.UpdateDirectionTimer(GetFrameTime());

    std::vector<Move> validMoves;

    if (ghostY > 0 && map->GetTile(ghostX, ghostY - 1) != WALLTILE) {
        float dist = ghost.IsInSpawn() ? std::sqrt(std::pow((ghostX - exitX), 2) + std::pow((ghostY - 1 - exitY), 2)) : 0.0f;
        validMoves.push_back({ Direction::UP, ghostX, ghostY - 1, dist });
    }
    if (ghostY < MAPSIZE - 1 && map->GetTile(ghostX, ghostY + 1) != WALLTILE) {
        float dist = ghost.IsInSpawn() ? std::sqrt(std::pow((ghostX - exitX), 2) + std::pow((ghostY + 1 - exitY), 2)) : 0.0f;
        validMoves.push_back({ Direction::DOWN, ghostX, ghostY + 1, dist });
    }
    if (ghostX > 0 && map->GetTile(ghostX - 1, ghostY) != WALLTILE) {
        float dist = ghost.IsInSpawn() ? std::sqrt(std::pow((ghostX - 1 - exitX), 2) + std::pow((ghostY - exitY), 2)) : 0.0f;
        validMoves.push_back({ Direction::LEFT, ghostX - 1, ghostY, dist });
    }
    if (ghostX < MAPSIZE - 1 && map->GetTile(ghostX + 1, ghostY) != WALLTILE) {
        float dist = ghost.IsInSpawn() ? std::sqrt(std::pow((ghostX + 1 - exitX), 2) + std::pow((ghostY - exitY), 2)) : 0.0f;
        validMoves.push_back({ Direction::RIGHT, ghostX + 1, ghostY, dist });
    }

    if (!ghost.IsInSpawn() && (ghostX == spawnX && ghostY == spawnY)) {
        validMoves.erase(
            std::remove_if(validMoves.begin(), validMoves.end(),
                [spawnX, spawnY, ghostX, ghostY](const Move& move) {
                    return (move.nextX == spawnX && move.nextY == spawnY);
                }),
            validMoves.end());
    }

    Direction forbiddenDirection = Direction::NONED;
    if (ghostcolor == "red" && !ghost.IsInSpawn() && Timer >= 3.0f && Timer < 8.0f) {
        int dx = exitX - ghostX;
        int dy = exitY - ghostY;
        if (std::abs(dx) > std::abs(dy)) {
            if (dx > 0) forbiddenDirection = Direction::RIGHT;
            else if (dx < 0) forbiddenDirection = Direction::LEFT;
        }
        else if (dy != 0) {
            if (dy > 0) forbiddenDirection = Direction::DOWN;
            else if (dy < 0) forbiddenDirection = Direction::UP;
        }
        validMoves.erase(
            std::remove_if(validMoves.begin(), validMoves.end(),
                [forbiddenDirection](const Move& move) { return move.dir == forbiddenDirection; }),
            validMoves.end());
    }

    if (ghost.IsInSpawn()) {
        if (!validMoves.empty()) {
            auto bestMove = std::min_element(validMoves.begin(), validMoves.end(),
                [](const Move& a, const Move& b) { return a.distance < b.distance; });
            ghost.ChangeDirection(bestMove->dir);
            ghost.UpdatePos();
        }
    }
    else {
        if (ghost.GetDirectionTimer() >= ghost.GetDirectionCooldown() && !validMoves.empty()) {
            static std::random_device rd;
            static std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(0, validMoves.size() - 1);
            int randomIndex = dis(gen);
            Direction trydirection = validMoves[randomIndex].dir;
            ghost.ChangeDirection(trydirection);
            ghost.UpdatePos();
            ghost.ResetDirectionTimer();
        }
        else {
            Direction currentDir = ghost.GetDirection();
            size_t nextX = ghostX, nextY = ghostY;
            bool canContinue = false;
            switch (currentDir) {
            case Direction::UP:
                if (ghostY > 0 && map->GetTile(ghostX, ghostY - 1) != WALLTILE) {
                    nextY--;
                    canContinue = true;
                }
                break;
            case Direction::DOWN:
                if (ghostY < MAPSIZE - 1 && map->GetTile(ghostX, ghostY + 1) != WALLTILE) {
                    nextY++;
                    canContinue = true;
                }
                break;
            case Direction::LEFT:
                if (ghostX > 0 && map->GetTile(ghostX - 1, ghostY) != WALLTILE) {
                    nextX--;
                    canContinue = true;
                }
                break;
            case Direction::RIGHT:
                if (ghostX < MAPSIZE - 1 && map->GetTile(ghostX + 1, ghostY) != WALLTILE) {
                    nextX++;
                    canContinue = true;
                }
                break;
            default:
                break;
            }
            if (canContinue && !(nextX == spawnX && nextY == spawnY && !ghost.IsInSpawn())) {
                ghost.ChangeDirection(currentDir);
                ghost.UpdatePos();
            }
            else if (!validMoves.empty()) {
                static std::random_device rd;
                static std::mt19937 gen(rd());
                std::uniform_int_distribution<> dis(0, validMoves.size() - 1);
                int randomIndex = dis(gen);
                Direction trydirection = validMoves[randomIndex].dir;
                ghost.ChangeDirection(trydirection);
                ghost.UpdatePos();
                ghost.ResetDirectionTimer();
            }
        }
    }

    ghost.HandleSpecialBehavior(map, Score, currentState); 
    ghost.SetNextWantedDirection(Direction::NONED);
    Ghosts[ghostcolor] = ghost;
}

void Game::RenderEnemies() {
    int mapWidth = MAPSIZE * TILESIZE;
    int mapHeight = MAPSIZE * TILESIZE;
    int offsetX = (SCREENWIDTH - mapWidth) / 2;
    int offsetY = SCREENHEIGHT * 0.02;

    std::vector<std::future<RenderData>> futures;
    for (auto const& pair : Ghosts) {
        std::string key = pair.first;
        futures.push_back(std::async(std::launch::async, [this, key, offsetX, offsetY]() {
            RenderData data;
            data.ghostX = Ghosts[key].GetRenderX() + TILESIZE / 2 + offsetX;
            data.ghostY = Ghosts[key].GetRenderY() + TILESIZE / 2 + offsetY;
            data.ghostDirection = Ghosts[key].GetDirection();
            if (data.ghostDirection == Direction::NONED) data.ghostDirection = Direction::RIGHT;
            data.ghostTexture = Textures["normal_pacman1"];
            if (pacman.GetCanEat()) {
                data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_RIPghost0"] : Textures["sprite_RIPghost1"];
            }
            else if (key == "green") {
                switch (data.ghostDirection) {
                case Direction::RIGHT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_GghostRIGHT0"] : Textures["sprite_GghostRIGHT1"]; break;
                case Direction::LEFT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_GghostLEFT0"] : Textures["sprite_GghostLEFT1"]; break;
                case Direction::UP: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_GghostUP0"] : Textures["sprite_GghostUP1"]; break;
                case Direction::DOWN: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_GghostDOWN0"] : Textures["sprite_GghostDOWN1"]; break;
                }
            }
            else if (key == "orange") {
                switch (data.ghostDirection) {
                case Direction::RIGHT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_OghostRIGHT0"] : Textures["sprite_OghostRIGHT1"]; break;
                case Direction::LEFT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_OghostLEFT0"] : Textures["sprite_OghostLEFT1"]; break;
                case Direction::UP: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_OghostUP0"] : Textures["sprite_OghostUP1"]; break;
                case Direction::DOWN: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_OghostDOWN0"] : Textures["sprite_OghostDOWN1"]; break;
                }
            }
            else if (key == "purple") {
                switch (data.ghostDirection) {
                case Direction::RIGHT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_PghostRIGHT0"] : Textures["sprite_PghostRIGHT1"]; break;
                case Direction::LEFT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_PghostLEFT0"] : Textures["sprite_PghostLEFT1"]; break;
                case Direction::UP: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_PghostUP0"] : Textures["sprite_PghostUP1"]; break;
                case Direction::DOWN: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_PghostDOWN0"] : Textures["sprite_PghostDOWN1"]; break;
                }
            }
            else if (key == "red") {
                switch (data.ghostDirection) {
                case Direction::RIGHT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_RghostRIGHT0"] : Textures["sprite_RghostRIGHT1"]; break;
                case Direction::LEFT: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_RghostLEFT0"] : Textures["sprite_RghostLEFT1"]; break;
                case Direction::UP: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_RghostUP0"] : Textures["sprite_RghostUP1"]; break;
                case Direction::DOWN: data.ghostTexture = (animationTimer < 0.1f) ? Textures["sprite_RghostDOWN0"] : Textures["sprite_RghostDOWN1"]; break;
                }
            }
            data.source = { 0, 0, (float)data.ghostTexture.width, (float)data.ghostTexture.height };
            data.dest = { data.ghostX, data.ghostY, TILESIZE, TILESIZE };
            data.origin = { TILESIZE / 2.0f, TILESIZE / 2.0f };
            return data;
            }));
    }

    for (auto& fut : futures) {
        RenderData data = fut.get();
        DrawTexturePro(data.ghostTexture, data.source, data.dest, data.origin, 0.0f, WHITE);
    }
}

void Game::RenderGameplay() {
    if (!map) return;

    int mapWidth = MAPSIZE * TILESIZE;
    int mapHeight = MAPSIZE * TILESIZE;
    int offsetX = (SCREENWIDTH - mapWidth) / 2;
    int offsetY = SCREENHEIGHT * 0.02;

    for (size_t y = 0; y < MAPSIZE; ++y) {
        for (size_t x = 0; x < MAPSIZE; ++x) {
            char tile = map->GetTile(x, y);
            Color color;
            switch (tile) {
            case WALLTILE:
                color = BLUE;
                break;
            case COINTILE:
            case EMPTYTILE:
            case GREENGHOSTTILE:
            case ORANGEGHOSTTILE:
            case PURPLEGHOSTTILE:
            case REDGHOSTTILE:
            case PACMANTILE:
            case GHOSTHOUSEEXITTILE:
            case POWERPELLETTILE:
                color = WHITE;
                break;
            case '-':
                color = BLACK;
                break;
            default:
                color = GRAY;
                break;
            }
            DrawRectangle(x * TILESIZE + offsetX, y * TILESIZE + offsetY, TILESIZE, TILESIZE, color);
            if (tile == COINTILE) {
                int centerX = x * TILESIZE + TILESIZE / 2 + offsetX;
                int centerY = y * TILESIZE + TILESIZE / 2 + offsetY;
                DrawCircle(centerX, centerY, TILESIZE / 7, GOLD);
            }
            else if (tile == POWERPELLETTILE) {
                int centerX = x * TILESIZE + TILESIZE / 2 + offsetX;
                int centerY = y * TILESIZE + TILESIZE / 2 + offsetY;
                DrawCircle(centerX, centerY, 2 * TILESIZE / 7, PINK);
            }
        }
    }

    DrawText(TextFormat("Score: %d", Score), offsetX, mapHeight + offsetY + 20, 20, WHITE);
    DrawText(TextFormat("Time: %d seconds", static_cast<int>(Timer)), offsetX, mapHeight + offsetY + 40, 20, WHITE);
    if (pacman.GetCanEat()) {
        DrawText(TextFormat("Power: %d seconds", static_cast<int>(10.0f - pacman.GetPowerPelletTimer())), offsetX, mapHeight + offsetY + 58, 20, PINK);
    }

    if (hardMode) {
        float timeLeft = HARDMODETIMELIMIT - Timer;
        int minutesLeft = static_cast<int>(timeLeft) / 60;
        int secondsLeft = static_cast<int>(timeLeft) % 60;
        DrawText(TextFormat("Time Left: %02d:%02d", minutesLeft, secondsLeft), SCREENWIDTH - 200, mapHeight + offsetY + 20, 20, RED);
    }

    float pacmanX = pacman.GetRenderX() + TILESIZE / 2 + offsetX;
    float pacmanY = pacman.GetRenderY() + TILESIZE / 2 + offsetY;
    Direction pacmandirection = pacman.GetDirection();
    if (pacmandirection == Direction::NONED) pacmandirection = Direction::RIGHT;

    float rotation = 0.0f;
    float scaleX = 1.0f;
    switch (pacmandirection) {
    case Direction::RIGHT:
        rotation = 0.0f;
        scaleX = 1.0f;
        break;
    case Direction::LEFT:
        rotation = 0.0f;
        scaleX = -1.0f;
        break;
    case Direction::UP:
        rotation = -90.0f;
        scaleX = 1.0f;
        break;
    case Direction::DOWN:
        rotation = 90.0f;
        scaleX = 1.0f;
        break;
    default:
        break;
    }

    Texture2D pacmanTexture = pacman.GetCanEat() ?
        ((animationTimer < 0.1f) ? Textures["super_pacman1"] : Textures["super_pacman2"]) :
        ((animationTimer < 0.1f) ? Textures["normal_pacman1"] : Textures["normal_pacman2"]);
    Rectangle source = { 0, 0, (float)pacmanTexture.width * scaleX, (float)pacmanTexture.height };
    Rectangle dest = { pacmanX, pacmanY, TILESIZE, TILESIZE };
    Vector2 origin = { TILESIZE / 2.0f, TILESIZE / 2.0f };
    DrawTexturePro(pacmanTexture, source, dest, origin, rotation, WHITE);

    RenderEnemies();
}