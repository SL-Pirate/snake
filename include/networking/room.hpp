//
// Created by slpirate on 12/24/26.
//

#pragma once

/// Maximum number of players per room
#define MAX_NUM_PLAYERS 2

#define MULTIPLAYER_SCREEN_WIDTH 624
#define MULTIPLAYER_SCREEN_HEIGHT 624
#define CELL_SIZE 16
#define FOOD_COUNT 3

#define GAME_START_EVENT "START"

#include <array>
#include <memory>
#include <unordered_map>
#include <optional>
#include <vector>
#include <enet/enet.h>

#include "enums.hpp"
#include "pos.hpp"

struct Player {
    std::string id; // Player id = player ip address
    std::string name;
    bool isAdmin = false;
    BodyColor color;
    ENetPeer *peer;
    std::vector<Pos> snake;
};

struct PlayerSendable {
    std::string id; // Player id = player ip address
    std::string name;
    bool isAdmin = false;
    BodyColor color;
    std::vector<Pos> snake;
};

class Room {
    std::array<std::shared_ptr<Player>, MAX_NUM_PLAYERS> players;
    std::string roomId;
    std::array<std::shared_ptr<Pos>, FOOD_COUNT> food;

    static std::unordered_map<std::string, std::shared_ptr<Room> > roomsById;
    static std::unordered_map<std::string, std::shared_ptr<Room> > roomsByPlayerId;

public:
    explicit Room(const std::string &roomId);

    [[nodiscard]] Pos genFood() const;

    [[nodiscard]] std::array<std::shared_ptr<Pos>, FOOD_COUNT> getFood() const;

    void sync(const std::string &playerId, const std::vector<Pos> &player) const;

    [[nodiscard]] std::array<std::shared_ptr<Player>, MAX_NUM_PLAYERS - 1> getOthers(const std::string &playerId) const;

    /// returns false if room is already full else true
    bool joinRoom(const std::shared_ptr<Player> &player);

    void disconnect(const std::string &playerId);

    std::string getRoomId();

    [[nodiscard]] bool isEmpty() const;

    [[nodiscard]] bool isFull() const;

    /// Generate initial snake based on the position in the players queue
    /// This function requires having an empty spot
    /// Otherwise returns an empty vector
    [[nodiscard]] std::vector<Pos> genSnake() const;

    std::vector<std::string> getPlayerNamesInRoom();

    std::array<ENetPeer *, MAX_NUM_PLAYERS> getPeers();

    static std::optional<Room> findRoom(const std::string &roomId);

    static std::shared_ptr<Room> findRoomByPlayerId(const std::string &playerId);
};
