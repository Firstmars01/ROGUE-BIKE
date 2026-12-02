// Module core.pathfinding (implémentation).
module;
#include <cassert>
import std;

module core.pathfinding;

namespace core {

    namespace {
        // Déplacement d'une case dans une direction (dx, dy)
        struct Step {
            int dx;
            int dy;
        };

        // Renvoie les cases parcourues depuis start dans chaque direction de steps, jusqu'à range cases ;
        // chaque rayon s'arrête avant la première case non praticable ou occupée
        std::vector<GridPos> RayTiles(const Grid& grid, const GridPos start, const int range,
                                      const std::vector<GridPos>& obstacles, const std::array<Step, 4>& steps) {
            auto tiles = std::vector<GridPos>{};
            if (range <= 0 || !grid.IsWalkable(start)) {
                return tiles;
            }
            for (const auto step : steps) {
                for (auto distance = 1; distance <= range; ++distance) {
                    const auto next = GridPos{start.x + step.dx * distance, start.y + step.dy * distance};
                    if (!grid.IsWalkable(next) || Contains(obstacles, next)) {
                        break;
                    }
                    tiles.push_back(next);
                }
            }
            return tiles;
        }
    }

    std::vector<GridPos> ReachableTiles(const Grid& grid, const GridPos start, const int range,
                                        const std::vector<GridPos>& obstacles) {
        auto reachable = std::vector<GridPos>{};
        if (range <= 0 || !grid.IsWalkable(start)) {
            return reachable;
        }

        // Distance en pas depuis start pour chaque case (-1 = pas encore visitée).
        // Parenthèses et non {} : avec {}, le vector prendrait les valeurs comme éléments
        // Contrat : on ne prend l'index que de cases praticables, donc dans la grille
        const auto indexOf = [&grid](const GridPos pos) {
            const auto index = grid.IndexOf(pos);
            assert(index.has_value());
            return *index;
        };
        auto distance = std::vector<int>(static_cast<std::size_t>(grid.GetWidth()) * static_cast<std::size_t>(grid.GetHeight()), -1);
        auto toVisit = std::queue<GridPos>{};
        distance[indexOf(start)] = 0;
        toVisit.push(start);

        constexpr auto directions = std::array{Direction::Up, Direction::Down, Direction::Left, Direction::Right};
        while (!toVisit.empty()) {
            const auto current = toVisit.front();
            toVisit.pop();
            const auto currentDistance = distance[indexOf(current)];
            // Portée atteinte : on n'explore pas plus loin depuis cette case
            if (currentDistance == range) {
                continue;
            }
            for (const auto direction : directions) {
                const auto next = Neighbour(current, direction);
                if (grid.IsWalkable(next) && !Contains(obstacles, next) && distance[indexOf(next)] < 0) {
                    distance[indexOf(next)] = currentDistance + 1;
                    reachable.push_back(next);
                    toVisit.push(next);
                }
            }
        }
        return reachable;
    }

    std::vector<GridPos> StraightLineTiles(const Grid& grid, const GridPos start, const int range,
                                           const std::vector<GridPos>& obstacles) {
        return RayTiles(grid, start, range, obstacles, {Step{0, -1}, Step{0, 1}, Step{-1, 0}, Step{1, 0}});
    }

    std::vector<GridPos> DiagonalTiles(const Grid& grid, const GridPos start, const int range,
                                       const std::vector<GridPos>& obstacles) {
        return RayTiles(grid, start, range, obstacles, {Step{-1, -1}, Step{1, -1}, Step{-1, 1}, Step{1, 1}});
    }

    std::vector<GridPos> JumpTiles(const Grid& grid, const GridPos start, const int range,
                                   const std::vector<GridPos>& obstacles) {
        auto tiles = std::vector<GridPos>{};
        if (range <= 0 || !grid.IsWalkable(start)) {
            return tiles;
        }
        for (auto dy = -range; dy <= range; ++dy) {
            for (auto dx = -range; dx <= range; ++dx) {
                const auto target = GridPos{start.x + dx, start.y + dy};
                // Ligne de vue : le saut passe au-dessus des entités, pas à travers les murs
                if (target != start && grid.IsWalkable(target) && !Contains(obstacles, target)
                    && HasLineOfSight(grid, start, target)) {
                    tiles.push_back(target);
                }
            }
        }
        return tiles;
    }

    std::vector<GridPos> MoveZone(const MoveStyle style, const Grid& grid, const GridPos start, const int range,
                                  const std::vector<GridPos>& obstacles) {
        switch (style) {
            case MoveStyle::StraightLines:
                return StraightLineTiles(grid, start, range, obstacles);
            case MoveStyle::Diagonals:
                return DiagonalTiles(grid, start, range, obstacles);
            case MoveStyle::Jump:
                return JumpTiles(grid, start, range, obstacles);
            case MoveStyle::Walk:
                break;
        }
        return ReachableTiles(grid, start, range, obstacles);
    }

}
