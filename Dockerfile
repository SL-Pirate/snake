# syntax=docker/dockerfile:1
#
# Dedicated server image. Builds only snake_server (enet + glaze), so none of
# the client dependencies (SDL, wxWidgets) or Conan are needed.
#
#   docker build -t snake-server .
#   docker run -d --name snake-server -p 7625:7625/udp snake-server

# ---- build ----
FROM docker.io/library/gcc:15-trixie AS build

# Keep in sync with conanfile.txt
ARG GLAZE_VERSION=9.1.0

RUN apt-get update \
    && apt-get install -y --no-install-recommends libenet-dev \
    && rm -rf /var/lib/apt/lists/*

# glaze is header-only
RUN mkdir -p /opt/glaze \
    && curl -fsSL "https://github.com/stephenberry/glaze/archive/refs/tags/v${GLAZE_VERSION}.tar.gz" \
       | tar -xz --strip-components=1 -C /opt/glaze

WORKDIR /src
COPY include/ include/
COPY server/ server/
COPY src/pos.cpp src/pos.cpp

# Mirrors the snake_server target in CMakeLists.txt.
# libstdc++/libgcc are linked statically so the runtime image does not need
# the (newer than Debian's) GCC 15 runtime.
RUN g++ -std=c++23 -O2 -DNDEBUG \
        -Iinclude -I/opt/glaze/include \
        server/*.cpp src/pos.cpp \
        -lenet -static-libstdc++ -static-libgcc \
        -o /snake_server

# ---- runtime ----
FROM docker.io/library/debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libenet7 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home snake

COPY --from=build /snake_server /usr/local/bin/snake_server

USER snake
# ENet is UDP only; ENET_PORT in include/networking/network.hpp
EXPOSE 7625/udp
# The server runs as PID 1 and installs no signal handlers, so it would ignore
# SIGTERM and make `docker stop` hang for 10s. It keeps no state worth saving.
STOPSIGNAL SIGKILL
ENTRYPOINT ["/usr/local/bin/snake_server"]
