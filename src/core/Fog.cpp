// Module core.fog (implémentation).
module;
#include <cassert>
import std;

module core.fog;

import core.attacks;

namespace core {

    namespace {
        // Les 8 cases voisines (diagonales comprises)
        constexpr std::array<GridPos, 8> neighbours{{{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}}};
        // Les 4 directions d'une rue
        constexpr std::array<GridPos, 4> streetSteps{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

        // Renvoie pos décalée de step
        constexpr GridPos Offset(const GridPos pos, const GridPos step) noexcept {
            return GridPos{pos.x + step.x, pos.y + step.y};
        }

        // Renvoie les cases praticables vues depuis viewer à radius cases au plus (ligne de vue : les murs arrêtent
        // la vue), viewer compris
        std::vector<GridPos> VisibleAround(const Grid& grid, const GridPos viewer, const int radius) {
            auto visible = std::vector<GridPos>{viewer};
            for (auto dy = -radius; dy <= radius; ++dy) {
                for (auto dx = -radius; dx <= radius; ++dx) {
                    const auto pos = GridPos{viewer.x + dx, viewer.y + dy};
                    if (pos != viewer && grid.IsInBounds(pos) && HasLineOfSight(grid, viewer, pos)) {
                        visible.push_back(pos);
                    }
                }
            }
            return visible;
        }

        // Renvoie les cases non praticables (murs) voisines de tiles, diagonales comprises (avec des doublons possibles)
        std::vector<GridPos> BordersOf(const Grid& grid, const std::vector<GridPos>& tiles) {
            auto borders = std::vector<GridPos>{};
            for (const auto tile : tiles) {
                for (const auto step : neighbours) {
                    const auto pos = Offset(tile, step);
                    if (grid.IsInBounds(pos) && !grid.IsWalkable(pos)) {
                        borders.push_back(pos);
                    }
                }
            }
            return borders;
        }
    }

    FogOfWar::FogOfWar(const Dungeon& dungeon)
        : width{dungeon.grid.GetWidth()},
          height{dungeon.grid.GetHeight()},
          roomOf(dungeon.grid.GetTiles().size(), noRoom),
          revealed(dungeon.grid.GetTiles().size(), false) {
        for (auto room = std::size_t{0}; room < dungeon.rooms.size(); ++room) {
            for (const auto tile : dungeon.rooms[room].Tiles()) {
                if (const auto index = dungeon.grid.IndexOf(tile)) {
                    roomOf[*index] = static_cast<int>(room);
                }
            }
        }
    }

    std::vector<GridPos> FogOfWar::RevealAround(const Dungeon& dungeon, const GridPos viewer) {
        const auto& grid = dungeon.grid;
        assert(grid.GetWidth() == width && grid.GetHeight() == height);   // même étage que le constructeur
        if (!grid.IsInBounds(viewer)) {
            return {};
        }
        // 1. La salle ou la rue du joueur, en entier
        auto seen = std::vector<GridPos>{};
        if (const auto room = RoomAt(viewer); room != noRoom) {
            seen = dungeon.rooms[static_cast<std::size_t>(room)].Tiles();
        } else if (grid.IsWalkable(viewer)) {
            seen = StreetFrom(grid, viewer);
        }
        // 2. Ce qu'il voit autour de lui, puis 3. les murs qui bordent tout cela
        std::ranges::copy(VisibleAround(grid, viewer, visionRadius), std::back_inserter(seen));
        std::ranges::copy(BordersOf(grid, seen), std::back_inserter(seen));
        return MarkRevealed(seen);
    }

    bool FogOfWar::IsRevealed(const GridPos pos) const noexcept {
        const auto index = CellIndex(width, height, pos);
        return index && revealed[*index];
    }

    int FogOfWar::RoomAt(const GridPos pos) const noexcept {
        const auto index = CellIndex(width, height, pos);
        return index ? roomOf[*index] : noRoom;
    }

    std::vector<GridPos> FogOfWar::StreetFrom(const Grid& grid, const GridPos start) const {
        // Parcours en largeur borné : chaque case de la carte entre au plus une fois dans la file
        auto visited = std::vector<bool>(revealed.size(), false);
        auto street = std::vector<GridPos>{};
        if (const auto first = CellIndex(width, height, start)) {
            visited[*first] = true;
            street.push_back(start);
        }
        for (auto next = std::size_t{0}; next < street.size(); ++next) {
            for (const auto step : streetSteps) {
                const auto pos = Offset(street[next], step);
                const auto index = CellIndex(width, height, pos);
                if (index && !visited[*index] && grid.IsWalkable(pos) && RoomAt(pos) == noRoom) {
                    visited[*index] = true;
                    street.push_back(pos);
                }
            }
        }
        return street;
    }

    std::vector<GridPos> FogOfWar::MarkRevealed(const std::vector<GridPos>& tiles) {
        auto fresh = std::vector<GridPos>{};
        for (const auto tile : tiles) {
            if (const auto index = CellIndex(width, height, tile); index && !revealed[*index]) {
                revealed[*index] = true;
                fresh.push_back(tile);
            }
        }
        return fresh;
    }

}
