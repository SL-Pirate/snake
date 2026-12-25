#include "../include/networking/network.hpp"
#include <glaze/glaze.hpp>
#include <utility>

bool Network::initialize() {
    if (enet_initialize() != 0) {
        return false;
    }
    isInitialized = true;
    atexit(enet_deinitialize);
    return true;
}

void Network::deinitialize() const {
    if (isInitialized) {
        enet_deinitialize();
    }
}

bool Network::createClient() {
    if (isInitialized) {
        client = enet_host_create(nullptr, 1, 1, 0, 0);
    }

    if (client == nullptr) {
        return false;
    }

    return true;
}

bool Network::connectToServer() {
    enet_address_set_host(&enetAddress, ENET_SERVER_HOST);
    enetAddress.port = ENET_PORT;
    server = enet_host_connect(client, &enetAddress, 1, 0);
    if (server == nullptr) {
        return false;
    }
    ENetEvent evt;
    if (enet_host_service(client, &evt, 5000) > 0 && evt.type == ENET_EVENT_TYPE_CONNECT) {
        return true;
    }

    enet_peer_reset(server);
    return false;
}

template<typename T>
void Network::sendPacket(NetworkPacket<T> data) const {
    const std::string json = glz::write_json(data).value_or("{}");
    const auto packet = enet_packet_create(json.data(), json.size(), ENET_PACKET_FLAG_RELIABLE);
    enet_peer_send(server, 0, packet);
    enet_host_flush(client);
}

bool Network::connectToSession(std::string roomId, std::string name) const {
    const auto data = NetworkPacket{
        .type = JOIN_ROOM, .data = std::optional{ConnectSessionData{.roomId = std::move(roomId), .name = std::move(name)}}
    };
    sendPacket(data);

    std::optional<NetworkPacket<std::string> > value = readPacket<std::string>(RESPONSE_TIMEOUT);
    return value.transform([](const NetworkPacket<std::string> &packet) {
        return packet.data == "OK";
    }).value_or(false);
}

std::optional<std::string> Network::createSession() const {
    const auto data = NetworkPacket<std::string>{.type = CREATE_ROOM, .data = std::nullopt};
    sendPacket(data);

    std::optional<NetworkPacket<std::string> > value = readPacket<std::string>(RESPONSE_TIMEOUT);
    return value.transform([](const NetworkPacket<std::string> &packet) { return packet.data; }).value_or(std::nullopt);
}

void Network::disconnectFromSession() const {
    enet_peer_disconnect(server, 0);
    ENetEvent evt;

    /* Allow up to 3 seconds for the disconnect to succeed
     * and drop any packets received packets.
     */
    while (enet_host_service(client, &evt, 3000) > 0) {
        switch (evt.type) {
            case ENET_EVENT_TYPE_RECEIVE:
                enet_packet_destroy(evt.packet);
                break;

            case ENET_EVENT_TYPE_DISCONNECT:
                puts("Disconnection succeeded.");
                return;
            default: ;
        }
    }

    /* We've arrived here, so the disconnect attempt didn't */
    /* succeed yet.  Force the connection down.             */
    enet_peer_reset(server);
}

template<typename T>
std::optional<NetworkPacket<T> > Network::readPacket(const long timeout) const {
    ENetEvent event;
    if (enet_host_service(client, &event, timeout) > 0) {
        if (event.type == ENET_EVENT_TYPE_RECEIVE) {
            std::string_view data(reinterpret_cast<const char *>(event.packet->data), event.packet->dataLength);
            auto packet = NetworkPacket<T>{};
            if (glz::read<netOpts>(packet, data)) {
                return std::nullopt;
            }

            enet_packet_destroy(event.packet);
            return packet;
        }
    }

    return std::nullopt;
}

std::vector<std::string> Network::discoverPlayers() const {
    if (!isInitialized) return std::vector<std::string>{};

    std::vector<std::string> players;

    sendPacket(NetworkPacket<std::string>{POLL_PLAYERS});
    auto packet = readPacket<std::vector<std::string> >(0);
    if (!packet || packet->data->empty()) return {};
    return std::move(packet->data).value();
}
