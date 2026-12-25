# Instalacion de PJScript

## Linux (Ubuntu/Debian)
sudo apt-get install build-essential libcurl4-openssl-dev libsqlite3-dev libncursesw5-dev
make

## Linux (Arch)
sudo pacman -S base-devel curl sqlite ncurses
make

## Linux (antiX)
sudo apt-get install build-essential libcurl4-openssl-dev libsqlite3-dev libncursesw5-dev
make

## macOS
brew install curl sqlite ncurses
make

## Windows (WSL)
Usa las instrucciones de Linux dentro de WSL.

## Android (Termux)
pkg install clang make curl sqlite
make
