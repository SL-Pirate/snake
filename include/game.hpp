#pragma once

#include "entity.hpp"
#include "main.hpp"
#include "networking/network.hpp"
#include "wxwids.hpp"
#include "sdl_window.hpp"

class Window;
class GraphicItem;
class Wall;
class Snake;
class Food;

typedef std::vector<std::unique_ptr<Food> > FoodContainer;

enum GameMode {
    SINGLE_PLAYER,
    CHAOTIC,
    MULTIPLAYER
};

// defining class Game
class Game {
    std::shared_ptr<Window> gameWin = nullptr;
    std::shared_ptr<SDL_Texture> background = nullptr;
    Arena arr;
    bool isKeyPressed = false;
    bool isPaused = false;
    std::unique_ptr<FoodContainer> foodContainer = nullptr;
    std::unique_ptr<Wall> wall = nullptr;
    cMain *parent = nullptr;
    int penaltyPerCentForGameQuitOnMultiPlayer = 10;
    std::shared_ptr<BodyColor> culpritSnake = nullptr;

    static void setDir(Dir currentDir, const Moves &dirs);

    static void setDir(Dir currentDir, const Moves &dirs, const std::shared_ptr<bool> &snake_moved);

    static Moves resetDirs();

    void singlePlayerEventHandler(wxTimerEvent &event);

    void chaoticEventHandler(wxTimerEvent &event);

    void stopGame(bool isMultiplayer) const;

public:
    Game(cMain *parent, const std::shared_ptr<Window> &gameWin);

    ~Game();

    void startSingleplayer();

    void startChaotic();

    void startMultiPlayer() const;

    void resume();

    std::unique_ptr<Snake> snake = nullptr;
    std::unique_ptr<Snake> snake1 = nullptr;
    std::unique_ptr<Snake> snake2 = nullptr;
    Network network = Network();
    GameMode gameMode = SINGLE_PLAYER;

    std::optional<std::string> onlineName;
};
