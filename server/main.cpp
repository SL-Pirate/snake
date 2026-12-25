//
// Created by slpirate on 12/24/26.
//

#include <iostream>
#include <random>
#include <string>
#include <enet/enet.h>
#include <glaze/json/write.hpp>

#include "networking/network.hpp"
#include "networking/event_handler.hpp"
#include "networking/room.hpp"

static std::mt19937 gen{std::random_device{}()};

int main() {
    if (enet_initialize() != 0) {
        std::cerr << "Failed to initialize. Aborting." << std::endl;
        return EXIT_FAILURE;
    }
    atexit(enet_deinitialize);

    ENetAddress address;
    ENetEvent event;
    address.host = ENET_HOST_ANY;
    address.port = ENET_PORT;
    const auto server = enet_host_create(&address, ENET_PROTOCOL_MAXIMUM_PEER_ID, 1, 0, 0);
    if (server == nullptr) {
        std::cerr << "Failed to create ENetHost. Aborting." << std::endl;
        return EXIT_FAILURE;
    }

    std::cout << "Starting server on " << address.host << ":" << address.port << std::endl;

    while (true) {
        while (enet_host_service(server, &event, 1) > 0) {
            if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
                disconnect(event);
            } else if (event.type == ENET_EVENT_TYPE_RECEIVE) {
                if (auto body = readPacket<std::string>(event); body.has_value()) {
                    switch (body.value().type) {
                        case CREATE_ROOM:
                            reply(event, createRoom(event));
                            break;
                        case JOIN_ROOM:
                            reply(event, joinRoom(event));
                            break;
                        case POLL_PLAYERS:
                            reply(event, getPlayersInRoom(event));
                            break;
                        case SYNC_PLAYER: {
                            const auto data = readPacket<SyncStateData>(event);
                            const auto room = Room::findRoom(data.value().data.value().roomId);
                            room->sync(
                                address_to_string(event.peer).value(),
                                data.value().data.value().snake
                            );
                            reply(event, "SYNCED");
                            break;
                        }
                        case GET_PLAYERS: {
                            const auto room = findRoomByEvent(event);
                            const auto players = room->getOthers(address_to_string(event.peer).value());
                            std::array<PlayerSendable, MAX_NUM_PLAYERS - 1> playersSendable;
                            std::ranges::transform(
                                players,
                                playersSendable.begin(),
                                [](const std::shared_ptr<Player> &player) {
                                    return PlayerSendable{
                                        .id = player->id,
                                        .name = player->name,
                                        .isAdmin = player->isAdmin,
                                        .color = player->color,
                                        .snake = player->snake
                                    };
                                }
                            );
                            reply(event, playersSendable);
                            break;
                        }
                        case START_GAME: {
                            auto room = findRoomByEvent(event);
                            broadcast(room.value().getPeers(), GAME_START_EVENT);
                            break;
                        }
                        default: ;
                    }
                }
            }

            enet_packet_destroy(event.packet);
        }
    }
}

template<typename T>
static std::optional<NetworkPacket<T> > readPacket(const ENetEvent &event) {
    std::string_view data(reinterpret_cast<const char *>(event.packet->data), event.packet->dataLength);
    auto packet = NetworkPacket<T>{};
    if (glz::read<Network::netOpts>(packet, data)) {
        return std::nullopt;
    }

    return packet;
}

static std::optional<std::string> address_to_string(const ENetPeer *peer) {
    char ip[64];
    if (enet_address_get_host_ip(&peer->address, ip, sizeof(ip)) == 0) {
        std::string ipStr = ip; // e.g. "192.168.1.10"
        return ip;
    }
    return std::nullopt;
}

static std::string createRoom(const ENetEvent &) {
    std::string rngStr = randomString();
    do {
        rngStr = randomString();
    } while (Room::findRoom(rngStr).has_value());
    const auto room = new Room(rngStr); // memory is managed internally. Do not delete
    return room->getRoomId();
}

static std::string joinRoom(const ENetEvent &event) {
    const auto data = readPacket<ConnectSessionData>(event);
    if (!data.has_value() || !data.value().data.has_value()) return "null";
    const auto roomId = data.value().data.value().roomId;
    auto room = Room::findRoom(roomId);
    if (!room.has_value()) return "ROOM_NOT_FOUND";
    if (room.value().isFull()) return "ROOM_FULL";
    room.value().joinRoom(
        std::make_shared<Player>(
            address_to_string(event.peer).value(),
            data.value().data.value().name,
            room.value().isEmpty(), // first to join is admin
            data.value().data.value().color,
            event.peer,
            room.value().genSnake()
        )
    );

    return "OK";
}

static std::vector<std::string> getPlayersInRoom(const ENetEvent &event) {
    auto room = findRoomByEvent(event);
    if (!room.has_value()) return std::vector<std::string>{};
    return room.value().getPlayerNamesInRoom();
}

static std::optional<Room> findRoomByEvent(const ENetEvent &event) {
    const auto data = readPacket<ConnectSessionData>(event);
    if (!data.has_value() || !data.value().data.has_value()) return std::nullopt;
    const auto roomId = data.value().data.value().roomId;
    return Room::findRoom(roomId);
}

std::string randomString() {
    static constexpr std::string_view chars ="ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    std::uniform_int_distribution<std::size_t> dist(0, chars.size() - 1);

    std::string s(7, '\0');
    for (char& c : s)
        c = chars[dist(gen)];
    return s;
}

static void disconnect(const ENetEvent &event) {
    const auto address = address_to_string(event.peer).value();
    const auto room = Room::findRoomByPlayerId(address);
    if (room == nullptr) return;
    room->disconnect(address);
}

template<typename T>
static void reply(const ENetEvent &event, T data) {
    const std::string json = glz::write_json(NetworkPacket<T>{RESPONSE, data}).value_or("{}");
    if (const auto packet = enet_packet_create(json.data(), json.size(), ENET_PACKET_FLAG_RELIABLE);
        enet_peer_send(event.peer, event.channelID, packet) < 0) {
        enet_packet_destroy(packet);
    }
}

template<typename T>
static void reply_to(ENetPeer *peer, T data) {
    const std::string json = glz::write_json(NetworkPacket<T>{RESPONSE, data}).value_or("{}");
    if (const auto packet = enet_packet_create(json.data(), json.size(), ENET_PACKET_FLAG_RELIABLE);
        enet_peer_send(peer, 0, packet) < 0) {
        enet_packet_destroy(packet);
    }
}

template<typename T>
static void broadcast(const std::array<ENetPeer *, MAX_NUM_PLAYERS> &peers, T data) {
    const std::string json = glz::write_json(NetworkPacket<T>{RESPONSE, data}).value_or("{}");
    const auto packet = enet_packet_create(json.data(), json.size(), ENET_PACKET_FLAG_RELIABLE);
    for (const auto peer: peers) {
        if (
            enet_peer_send(peer, 0, packet) < 0) {
            enet_packet_destroy(packet);
        }
    }
}
