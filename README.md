# 💣 Bomberman

A classic **Bomberman** clone built with **C++** and **Raylib**.  
Navigate the grid, place bombs and eliminate enemies!

---

## 🎮 Features

- **Grid-based movement** — move up, down, left, right
- **Bomb placement** — press Space to drop a bomb
- **Explosion mechanics** — bombs explode in a cross pattern (up, down, left, right)
- **Randomized range** — each bomb has a random explosion radius (1–5 tiles)
- **Enemy AI** — enemies patrol the map and chase the player
- **Destructible blocks** — some blocks can be destroyed by explosions
- **Score tracking** — each enemy killed increases your score
- **Timer** — tracks how long you survive
- **Sound effects** — explosions, bomb drops, enemy deaths, and player death

---

## 🛠️ Technologies Used

- **C++** — core game logic
- **Raylib** — 2D rendering, input handling, audio

---

## 🚀 How to Build

### Requirements

Install Raylib:

```bash
# Ubuntu / Debian
sudo apt install libraylib-dev

# Or build from source
git clone https://github.com/raysan5/raylib.git
cd raylib
mkdir build && cd build
cmake ..
make
sudo make install

### Compile

g++ -o bomber_man bomber_man.cpp \
    -lraylib -lm -lpthread -ldl -lrt -lX11
