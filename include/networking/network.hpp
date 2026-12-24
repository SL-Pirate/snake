# pragma once

#include <memory>
#include <enet/enet.h>
#include <optional>
#include <glaze/core/opts.hpp>

#include "enums.hpp"
#include "pos.hpp"

constexpr long RESPONSE_TIMEOUT = 5000;

template <typename T>
struct NetworkPacket;

class Network {
    std::unique_ptr<ENetHost> client = nullptr;
    bool isInitialized = false;
    std::unique_ptr<ENetAddress> enetAddress = nullptr;
    std::unique_ptr<ENetPeer> server = nullptr;
    std::unique_ptr<ENetEvent> event = nullptr;

    bool connectToServer();

    template <typename T>
    void sendPacket(NetworkPacket<T> data) const;

public:
    static constexpr glz::opts netOpts{.null_terminated = false};

    bool initialize();

    void deinitialize() const;

    bool createClient();

    [[nodiscard]] bool connectToSession(std::string roomId, std::string name) const;

    void disconnectFromSession() const;

    [[nodiscard]] std::optional<std::string> createSession() const;

    // will block the thread for timeout milliseconds
    template <typename T>
    [[nodiscard]] std::optional<NetworkPacket<T>> readPacket(long timeout) const;

    [[nodiscard]] std::vector<std::string> discoverPlayers() const;
};

enum NetworkEventType {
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
    std::vector<Pos> snake;
};
