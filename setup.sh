#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"

if ! dpkg -s qt6-base-dev libqt6sql6-mysql mysql-server mysql-client cmake build-essential >/dev/null 2>&1; then
    sudo apt update
    sudo DEBIAN_FRONTEND=noninteractive apt install -y build-essential cmake qt6-base-dev libqt6sql6-mysql mysql-server mysql-client
fi

sudo service mysql start
sudo mysql < db_tab.sql
sudo mysql <<'SQL'
CREATE USER IF NOT EXISTS 'student'@'localhost' IDENTIFIED BY 'SkolskyTest_11!';
GRANT SELECT, INSERT ON cvicenie11.* TO 'student'@'localhost';
SQL

cmake -S server -B build/server
cmake --build build/server -j2
cmake -S client -B build/client
cmake --build build/client -j2

echo "Hotovo. Server: ./build/server/server"
echo "Klient: ./build/client/client"
