FROM node:22-bookworm-slim AS toolchain

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        git \
        jq \
        ripgrep \
        build-essential \
        cmake \
        ninja-build \
        clang-format \
        qt6-base-dev \
        qt6-declarative-dev \
        libgl1-mesa-dev \
    && rm -rf /var/lib/apt/lists/*

RUN npm install -g @anthropic-ai/claude-code

FROM toolchain AS build

COPY CMakeLists.txt /src/
COPY libs /src/libs
COPY apps /src/apps
RUN cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release -DGUILD_BUILD_TESTS=OFF \
    && cmake --build /build --target guild guild-worker

FROM toolchain

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        fonts-dejavu-core \
        python3 \
        python3-venv \
        qml6-module-qtqml \
        qml6-module-qtqml-models \
        qml6-module-qtqml-workerscript \
        qml6-module-qtquick \
        qml6-module-qtquick-controls \
        qml6-module-qtquick-layouts \
        qml6-module-qtquick-templates \
        qml6-module-qtquick-window \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /build/apps/cli/guild /build/apps/worker/guild-worker /usr/local/bin/
COPY docker/team.md /etc/claude-code/CLAUDE.md

USER node
ENV HOME=/home/agent
ENV QT_QPA_PLATFORM=offscreen
WORKDIR /work
