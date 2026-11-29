FROM mcr.microsoft.com/devcontainers/base:noble
USER root
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y \
    build-essential cmake qt6-base-dev libqt6sql6-mysql qt6-qpa-plugins \
    libxcb-cursor0 mysql-server mysql-client \
    && rm -rf /var/lib/apt/lists/*
