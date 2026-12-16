#!/bin/sh
# With DISPLAY set, use the host's X server. Otherwise serve the app in the browser on port 6080.
if [ -z "$DISPLAY" ]; then
    export DISPLAY=:1
    Xvfb :1 -screen 0 1600x1000x24 &
    sleep 1
    x11vnc -display :1 -forever -shared -nopw -quiet &
    websockify --web /usr/share/novnc 6080 localhost:5900 &
fi
exec SynapseVisionLab "$@"
