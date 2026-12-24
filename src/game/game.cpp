#include "game.hpp"

#include <SDL_image.h>
#include <thread>
#include <wx/wx.h>

#include "sdl_window.hpp"
#include "entity.hpp"
#include "error.hpp"
#include "sound.hpp"

Game::Game(cMain *parent, const std::shared_ptr<Window> &gameWin) {
    this->parent = parent;
    this->gameWin = gameWin;
    // IMG_Init returns the same number that is passed
    if (IMG_Init(IMG_INIT_PNG) == 0) {
        throw ImageInitError();
    }
    if (TTF_Init() != 0) {
        throw TTF_InitError();
    };
    if (Mix_Init(MIX_INIT_MP3) == 0 || Mix_OpenAudio(48000, MIX_DEFAULT_FORMAT, 2, 1024) != 0) {
        Sound::hasSound = false;
    } else {
        Sound::hasSound = true;
    }
}

void Game::stopGame(const bool isMultiplayer) const {
    if (parent->m_timer.IsRunning()) {
        parent->m_timer.Stop();
    }

    // waiting for the game over music to finish (only if exists)
    if (Sound::hasSound) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    gameWin->clearRen();

    if (isMultiplayer) {
        parent->quit(penaltyPerCentForGameQuitOnMultiPlayer, culpritSnake);
    } else {
        parent->quit();
    }
}

Game::~Game() {
    gameWin->hide();
    gameWin = nullptr;

    Mix_CloseAudio();
    IMG_Quit();
    TTF_Quit();
    Mix_Quit();
    SDL_Quit();
}

void Game::resume() {
    isPaused = false;
    isKeyPressed = false;
}

void Game::setDir(const Dir currentDir, const Moves &dirs) {
    for (int i = 0; i <= NUM_CHAINED_MOVES_ALLOWED; i++) {
        if ((*dirs)[i] != none) {
            continue;
        }

        (*dirs)[i] = currentDir;
        break;
    }
}

void Game::setDir(const Dir currentDir, const Moves &dirs, const std::shared_ptr<bool> &snake_moved) {
    for (int i = 0; i <= NUM_CHAINED_MOVES_ALLOWED; i++) {
        if ((*dirs)[i] != none) {
            continue;
        }

        (*dirs)[i] = currentDir;
        break;
    }

    *snake_moved = true;
}

Moves Game::resetDirs() {
    // setting chained inputs (directions) to none
    auto dirs = std::make_shared<std::array<Dir, NUM_CHAINED_MOVES_ALLOWED> >();
    for (int i = 0; i < NUM_CHAINED_MOVES_ALLOWED; i++) {
        (*dirs)[i] = none;
    }

    return dirs;
}
