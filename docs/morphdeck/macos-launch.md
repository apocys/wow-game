# Launch wow-game / AzerothCore on macOS

This repo is an AzerothCore-based server. On a Mac laptop, the clean path is Docker first, native build second.

## Option A — Docker quick start, recommended first

Requirements:

- Docker Desktop for Mac installed and running
- Git

Install Docker Desktop if `docker` is missing:

```bash
brew install --cask docker
open -a Docker
# Wait until Docker Desktop says it is running, then verify:
docker --version
docker compose version
```

Commands:

```bash
git clone https://github.com/apocys/wow-game.git
cd wow-game

# AzerothCore Docker initializes authserver/worldserver configs inside env/dist/etc.
# We only pre-seed the MorphDeck module config.
mkdir -p env/dist/etc
cp modules/mod-morphdeck/conf/morphdeck.conf.dist env/dist/etc/morphdeck.conf

docker compose up -d --build
```

Then inspect logs:

```bash
docker compose logs -f ac-worldserver
docker compose logs -f ac-authserver
```

If you want to verify configs were generated:

```bash
ls env/dist/etc
```

Once the worldserver is running, use the server console or an in-game GM account:

```text
.morphdeck status
```

Expected:

```text
MorphDeck status: module loaded. Next milestone: Purrli -> Deck 1/12 -> Wind Curl.
```

## Option B — Native macOS build

Requirements:

```bash
brew install cmake boost openssl readline mysql-client git clang-format
```

Configure/build:

```bash
git clone https://github.com/apocys/wow-game.git
cd wow-game
mkdir -p build
cd build
cmake .. \
  -DCMAKE_INSTALL_PREFIX=$HOME/azerothcore-wow-game \
  -DTOOLS=0 \
  -DSCRIPTS=static \
  -DMODULES=static \
  -DWITH_WARNINGS=0
make -j"$(sysctl -n hw.ncpu)"
make install
```

Config:

```bash
cd $HOME/azerothcore-wow-game/etc
cp authserver.conf.dist authserver.conf
cp worldserver.conf.dist worldserver.conf
cp /path/to/wow-game/modules/mod-morphdeck/conf/morphdeck.conf.dist morphdeck.conf
```

Run:

```bash
$HOME/azerothcore-wow-game/bin/authserver
$HOME/azerothcore-wow-game/bin/worldserver
```

## Important notes

- AzerothCore needs WotLK 3.3.5a client data/maps/vmaps/mmaps for a real playable server.
- Docker is easier for first validation; native build is better once you actively debug C++.
- The first MorphDeck milestone only proves module loading and command wiring. Purrli/Wind Curl comes next.
