# pragma once

#include <enet/enet.h>
#include <optional>
#include <glaze/core/opts.hpp>

#include "enums.hpp"
#include "pos.hpp"

#define ENET_SERVER_HOST "75.119.129.60"
#define ENET_PORT 7625

constexpr long RESPONSE_TIMEOUT = 5000;

template <typename T>
struct NetworkPacket;

class Network {
    ENetHost* client = nullptr;
    bool isInitialized = false;
    ENetAddress enetAddress = {};
    ENetPeer* server = nullptr;

public:
    static constexpr glz::opts netOpts{.null_terminated = false};

    bool initialize();

    void deinitialize() const;

    bool createClient();

    [[nodiscard]] bool connectToSession(std::string roomId, std::string name) const;

    void disconnectFromSession() const;

    bool connectToServer();

    [[nodiscard]] std::optional<std::string> createSession() const;

    // will block the thread for timeout milliseconds
    template <typename T>
    [[nodiscard]] std::optional<NetworkPacket<T>> readPacket(long timeout) const;

    template <typename T>
    void sendPacket(NetworkPacket<T> data) const;

    [[nodiscard]] std::vector<std::string> discoverPlayers() const;
};

enum NetworkEventType {
    RESPONSE = -1,
    CREATE_ROOM = 0,
    JOIN_ROOM = 1,
    POLL_PLAYERS = 2,
    SYNC_PLAYER = 3,
    GET_PLAYERS = 4,
    START_GAME = 5,
};

template <typename T>
struct NetworkPacket { // NOLINT(*-pro-type-member-init)
    NetworkEventType type;
    std::optional<T> data;
};

struct ConnectSessionData {
    std::string roomId;
    std::string name;
    BodyColor color;

    // to check if matches the server version
    std::string clientVersion;
};

struct SyncStateData {
    std::string roomId;
    std::vector<Pos> snake;
};
