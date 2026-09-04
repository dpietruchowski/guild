FROM node:22-bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates \
        git \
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

USER node
ENV HOME=/home/agent
ENV QT_QPA_PLATFORM=offscreen
WORKDIR /work
