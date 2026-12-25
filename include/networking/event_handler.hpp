#pragma once

#include <optional>
#include <enet/enet.h>

#include "room.hpp"

template<typename T>
static std::optional<NetworkPacket<T> > readPacket(const ENetEvent &event);

static std::optional<std::string> address_to_string(const ENetPeer *peer);

static std::string createRoom(const ENetEvent &event);

static std::string joinRoom(const ENetEvent &event);

static std::vector<std::string> getPlayersInRoom(const ENetEvent &event);

static std::optional<Room> findRoomByEvent(const ENetEvent &event);

std::string randomString();

static void disconnect(const ENetEvent &event);

template <typename T>
static void reply(const ENetEvent &event, T data);

template<typename T>
static void reply_to(ENetPeer *peer, T data);

template<typename T>
static void broadcast(const std::array<ENetPeer *, MAX_NUM_PLAYERS> &peers, T data);
