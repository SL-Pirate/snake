//
// Created by slpirate on 12/25/26.
//

#include <wx/wx.h>

#include "error.hpp"
#include "game.hpp"

void Game::startSingleplayer() {
    background = gameWin->loadTexture(openRes("gfx/grass-pattern.png")); // res/gfx/grass-pattern.png
    foodContainer = std::make_unique<FoodContainer>(NUM_FOOD_ITEMS_SINGLE_PLAYER);

    // arr[ROWS()][COLS()]
    // equates to arr[y][x]
    arr = Arena(ROWS());
    for (int i = 0; i < ROWS(); i++) {
        arr[i] = std::vector<std::shared_ptr<GraphicItem> >(COLS());
    }

    for (int i = 0; i < ROWS(); i++) {
        for (int j = 0; j < COLS(); j++) {
            arr[i][j] = nullptr;
        }
    }

    wall = std::make_unique<Wall>(gameWin, &arr);

    // implementing snake & food
    snake = std::make_unique<Snake>(gameWin, &arr, parent->difficulty /*1000/parent->difficulty->GetValue()*/, RED);
    for (int i = 0; i < NUM_FOOD_ITEMS_SINGLE_PLAYER; i++) {
        (*foodContainer)[i] = std::make_unique<Food>(gameWin, &arr);
    }

    parent->m_timer.Bind(wxEVT_TIMER, &Game::singlePlayerEventHandler, this);
    parent->m_timer.Start(1000 / parent->difficulty->GetValue());
}

void Game::singlePlayerEventHandler(wxTimerEvent &) {
    Moves dirs = resetDirs();
    SDL_Event evnt;
    while (SDL_PollEvent(&evnt)) {
        if (evnt.type == SDL_QUIT) {
            stopGame(false);
        } else if (evnt.type == SDL_KEYDOWN) {
            switch (evnt.key.keysym.sym) {
                case SDLK_UP:
                    isKeyPressed = true;
                    setDir(up, dirs);
                    break;
                case SDLK_DOWN:
                    isKeyPressed = true;
                    setDir(down, dirs);
                    break;
                case SDLK_LEFT:
                    isKeyPressed = true;
                    setDir(left, dirs);
                    break;
                case SDLK_RIGHT:
                    isKeyPressed = true;
                    setDir(right, dirs);
                    break;
                case SDLK_ESCAPE:
                    isKeyPressed = true;
                    isPaused = true;
                    parent->pause();
                    break;
                case SDLK_q:
                    stopGame(false);
                default: ;
            }
        }
    }

    gameWin->clearRen();

    bool canKeepGoing = true;
    // move the snake
    if (isKeyPressed) {
        if (!isPaused) {
            canKeepGoing = snake->move(dirs);
            dirs = resetDirs();
            isKeyPressed = false;
        }
    } else {
        canKeepGoing = snake->move();
    }

    // refresh food
    try {
        for (int i = 0; i < NUM_FOOD_ITEMS_SINGLE_PLAYER; i++) {
            (*foodContainer)[i]->genFood();
        }
    } catch (GridSpaceFullError &) {
        canKeepGoing = false;
    }

    // displaying everything on screen
    gameWin->render(background);
    gameWin->render(snake->font->getItem());
    for (int i = 0; i < ROWS(); i++) {
        for (int j = 0; j < COLS(); j++) {
            if (arr[i][j] != nullptr) {
                gameWin->render(arr[i][j]);
            }
        }
    }

    if (!canKeepGoing) {
        stopGame(false);
    }
    gameWin->display();
}
