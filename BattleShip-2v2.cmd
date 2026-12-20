@echo off
title BattleShip IT4062 - 2 vs 2
wsl.exe -d IT4062-BattleShip -u player --cd /home/player --exec /usr/bin/env XDG_RUNTIME_DIR=/home/player/game/runtime /usr/bin/python3 /home/player/game/start.py --2v2
if errorlevel 1 pause
