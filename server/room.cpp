//
// Created by slpirate on 12/24/26.
//

#include "networking/room.hpp"

#include <algorithm>
#include <iostream>
#include <random>
#include <unordered_map>
#include <glaze/core/reflect.hpp>

static std::mt19937 gen{std::random_device{}()};

void Room::disconnect(const std::string &playerId) {
    auto playerFound = false;
    for (int i = 0; i < MAX_NUM_PLAYERS; i++) {
        if (players[i] == nullptr) { continue; }
        if (players[i]->id == playerId) {
            players[i] = nullptr;
            playerFound = true;
            break;
        }
    }

    if (playerFound) {
        roomsByPlayerId.erase(playerId);
    } else {
        std::cerr << "Player by id: " << playerId << " not found!!!" << std::endl;
    }
}

std::optional<Room> Room::findRoom(const std::string &roomId) {
    const auto room = roomsById[roomId];
    if (room == nullptr) return std::nullopt;

    return *room;
}

std::shared_ptr<Room> Room::findRoomByPlayerId(const std::string &playerId) {
    return roomsByPlayerId[playerId];
}

static_assert(
    MAX_NUM_PLAYERS == 2,
    "Room::getSnake is implemented for 2 slots only. Update the implementation to add more slots");

std::vector<Pos> Room::genSnake() const {
    const auto center = Pos{
        (MULTIPLAYER_SCREEN_WIDTH / CELL_SIZE - 1) / 2 + 1, (MULTIPLAYER_SCREEN_HEIGHT / CELL_SIZE - 1) / 2 + 1
    };

    for (int i = 0; i < MAX_NUM_PLAYERS; i++) {
        if (players[i] == nullptr) {
            switch (i) {
                case 1:
                    return {{center.getX() + 2, center.getY()}, {center.getX() + 1, center.getY()}};
                case 2:
                    return {{center.getX() - 2, center.getY()}, {center.getX() - 1, center.getY()}};
                default: return {};
            }
        }
    }

    return {};
}

std::array<std::shared_ptr<Player>, MAX_NUM_PLAYERS - 1> Room::getOthers(const std::string &playerId) const {
    std::array<std::shared_ptr<Player>, MAX_NUM_PLAYERS - 1> others = {};
    int playerSlot = 0;

    for (const auto &player: players) {
        if (player->id == playerId) {
            continue;
        }

        others[playerSlot++] = player;
    }

    return others;
}

std::vector<std::string> Room::getPlayerNamesInRoom() {
    std::vector<std::string> out;

    std::ranges::transform(players, out.begin(), [](const std::shared_ptr<Player> &player) { return player->name; });

    return out;
}

std::string Room::getRoomId() {
    return roomId;
}

bool Room::isEmpty() const {
    bool isEmpty = true;

    for (const auto &player: players) {
        if (player != nullptr) {
            isEmpty = false;
            break;
        }
    }

    return isEmpty;
}

bool Room::isFull() const {
    bool isFull = true;

    for (const auto &player: players) {
        if (player == nullptr) {
            isFull = false;
        }
    }

    return isFull;
}

Room::Room(const std::string &roomId) {
    this->roomId = roomId;
    roomsById.emplace(roomId, this);
}

void Room::sync(const std::string &playerId, const std::vector<Pos> &player) const {
    for (int i = 0; i < MAX_NUM_PLAYERS; i++) {
        if (players[i] != nullptr && players[i]->id == playerId) {
            players[i]->snake = player;
        }
    }
}

bool Room::joinRoom(const std::shared_ptr<Player> &player) {
    for (int i = 0; i < MAX_NUM_PLAYERS; i++) {
        if (players[i] == nullptr) {
            players[i] = player;
            return true;
        }
    }

    return false;
}

std::array<std::shared_ptr<Pos>, 3> Room::getFood() const {
    return food;
}

Pos Room::genFood() const {
    std::vector<Pos> slots = {};
    for (int x = 0; x < MULTIPLAYER_SCREEN_WIDTH; x++) {
        for (int y = 0; y < MULTIPLAYER_SCREEN_HEIGHT; y++) {
            slots.emplace_back(x, y);
        }
    }

    for (const auto &player: players) {
        for (const auto block: player->snake) {
            std::erase(slots, block);
        }
    }

    for (const auto &foodItem: food) {
        if (foodItem == nullptr) continue;
        std::erase(slots, *foodItem);
    }

    std::uniform_int_distribution<std::size_t> dist(0, slots.size() - 1);
    const auto picked = slots[dist(gen)];

    return picked;
}

std::array<ENetPeer *, 2> Room::getPeers() {
    std::array<ENetPeer *, MAX_NUM_PLAYERS> peers{};
    std::ranges::transform(players, peers.begin(), [](const std::shared_ptr<Player> &player) { return player->peer; });
    return peers;
}

std::unordered_map<std::string, std::shared_ptr<Room> > Room::roomsById = {};

std::unordered_map<std::string, std::shared_ptr<Room> > Room::roomsByPlayerId = {};
