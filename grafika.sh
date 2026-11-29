#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

# --check je iba automaticky test v GitHub Actions.
if [[ "${1:-}" != "--check" ]]; then
    if [[ ! -x build/server/server || ! -x build/client/client ]]; then
        bash setup.sh
    else
        sudo service mysql start
    fi
fi

if ! command -v Xvfb >/dev/null || ! command -v x11vnc >/dev/null ||
   ! command -v websockify >/dev/null || ! command -v xdotool >/dev/null ||
   ! command -v fluxbox >/dev/null || [[ ! -f /usr/share/novnc/vnc.html ]]; then
    sudo apt update
    sudo apt install -y xvfb x11vnc novnc websockify x11-utils xdotool fluxbox libxcb-cursor0
fi

log=$(mktemp -d)
pids=()
cleanup() {
    for ((i=${#pids[@]}-1; i>=0; i--)); do
        kill "${pids[i]}" 2>/dev/null || true
    done
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

port_ready() {
    (echo >/dev/tcp/127.0.0.1/"$1") 2>/dev/null
}

# Ak uz server bezi v prvom terminali, pouzijeme ho.
if ! port_ready 12345; then
    ./build/server/server >"$log/server.log" 2>&1 &
    pids+=("$!")
    for i in {1..30}; do
        if port_ready 12345; then break; fi
        sleep 0.2
    done
    if ! port_ready 12345; then
        cat "$log/server.log"
        exit 1
    fi
fi

if port_ready 6081 || port_ready 5909; then
    echo "Port 6081/5909 uz bezi. Ukonci predchadzajuci grafika.sh cez Ctrl+C."
    exit 1
fi

display=99
while [[ -e "/tmp/.X11-unix/X$display" || -e "/tmp/.X$display-lock" ]]; do
    display=$((display+1))
done
export DISPLAY=":$display"
export QT_QPA_PLATFORM=xcb
Xvfb "$DISPLAY" -screen 0 1024x768x24 -nolisten tcp >"$log/xvfb.log" 2>&1 &
pids+=("$!")

for i in {1..30}; do
    if xdpyinfo >/dev/null 2>&1; then break; fi
    sleep 0.2
done
if ! xdpyinfo >/dev/null 2>&1; then
    cat "$log/xvfb.log"
    exit 1
fi

fluxbox >"$log/fluxbox.log" 2>&1 &
pids+=("$!")

x11vnc -storepasswd vscode "$log/passwd" >/dev/null
x11vnc -display "$DISPLAY" -localhost -rfbport 5909 -rfbauth "$log/passwd" \
    -forever -shared -noshm >"$log/vnc.log" 2>&1 &
pids+=("$!")

websockify --web=/usr/share/novnc 127.0.0.1:6081 127.0.0.1:5909 >"$log/web.log" 2>&1 &
pids+=("$!")

./build/client/client >"$log/client.log" 2>&1 &
client_pid=$!
pids+=("$client_pid")

for i in {1..40}; do
    if curl -fsS http://127.0.0.1:6081/vnc.html >/dev/null 2>&1 &&
       xdotool search --onlyvisible --name 'Zadanie 10 - Qt klient' >/dev/null 2>&1 &&
       port_ready 5909; then
        break
    fi
    sleep 0.25
done
if ! curl -fsS http://127.0.0.1:6081/vnc.html >/dev/null ||
   ! xdotool search --onlyvisible --name 'Zadanie 10 - Qt klient' >/dev/null ||
   ! port_ready 5909; then
    echo "Grafiku sa nepodarilo spustit. Logy:"
    cat "$log"/*.log
    exit 1
fi

echo "Qt okno a noVNC su pripravene."
echo "Port: 6081 (Private), heslo: vscode"
if [[ -n "${CODESPACE_NAME:-}" && -n "${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN:-}" ]]; then
    echo "https://${CODESPACE_NAME}-6081.${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN}/vnc.html?autoconnect=1&resize=scale"
else
    echo "http://127.0.0.1:6081/vnc.html?autoconnect=1&resize=scale"
fi
echo "Logy: $log"

if [[ "${1:-}" == "--check" ]]; then
    python3 - <<'PY'
import socket
with socket.create_connection(("127.0.0.1", 5909), timeout=3) as s:
    greeting = s.recv(12)
    assert greeting.startswith(b"RFB "), greeting
    print("VNC: ", greeting.decode().strip())
PY
    echo "OK: Qt okno, VNC spojenie a noVNC web."
    exit 0
fi

echo "Terminal nechaj otvoreny; Ctrl+C ukonci tuto graficku relaciu."
wait "$client_pid"
