// Module core.bossPatterns (implémentation).
module;
import std;

module core.bossPatterns;

namespace core {

    namespace {
        // Indique si toutes les cases du carré de size x size en topLeft vérifient canStand
        bool SquareFits(const GridPos topLeft, const int size, const std::function<bool(GridPos)>& canStand) {
            for (auto dy = 0; dy < size; ++dy) {
                for (auto dx = 0; dx < size; ++dx) {
                    if (!canStand(GridPos{topLeft.x + dx, topLeft.y + dy})) {
                        return false;
                    }
                }
            }
            return true;
        }
    }

    std::vector<GridPos> ShotLines(const Grid& grid, const std::vector<GridPos>& footprint) {
        auto tiles = std::vector<GridPos>{};
        constexpr auto directions = std::array{Direction::Up, Direction::Down, Direction::Left, Direction::Right};
        for (const auto& start : footprint) {
            for (const auto direction : directions) {
                // Une case par pas jusqu'au mur : au plus largeur + hauteur de la grille, donc boucle bornée
                auto current = Neighbour(start, direction);
                while (grid.IsWalkable(current)) {
                    if (!Contains(footprint, current) && !Contains(tiles, current)) {
                        tiles.push_back(current);
                    }
                    current = Neighbour(current, direction);
                }
            }
        }
        return tiles;
    }

    std::vector<GridPos> AimedImpact(const Grid& grid, const std::vector<GridPos>& footprint, const GridPos target,
                                     const Attack& attack) {
        const auto seen = std::ranges::any_of(footprint, [&grid, target](const GridPos tile) {
            return HasLineOfSight(grid, tile, target);
        });
        if (!seen) {
            return {};
        }
        return AffectedTiles(grid, attack, target);
    }

    GridPos ChargeStepToward(const GridPos topLeft, const int size, const GridPos target) noexcept {
        // -1 avant le carré, 0 dans sa bande, 1 après
        const auto axis = [size](const int from, const int value) {
            return value < from ? -1 : (value >= from + size ? 1 : 0);
        };
        return GridPos{axis(topLeft.x, target.x), axis(topLeft.y, target.y)};
    }

    ChargeResult ChargeLane(const GridPos topLeft, const int size, const GridPos step,
                            const std::function<bool(GridPos)>& canStand, const std::function<bool(GridPos)>& canStop,
                            const int maxSteps) {
        auto result = ChargeResult{{}, topLeft};
        if (step == GridPos{0, 0}) {
            return result;
        }
        auto current = topLeft;
        for (auto count = 0; count < maxSteps; ++count) {
            const auto next = GridPos{current.x + step.x, current.y + step.y};
            // En diagonale : les deux positions intermédiaires doivent tenir aussi (pas de passage entre deux coins)
            const auto diagonal = step.x != 0 && step.y != 0;
            const auto corners = !diagonal || (SquareFits(GridPos{next.x, current.y}, size, canStand)
                                               && SquareFits(GridPos{current.x, next.y}, size, canStand));
            if (!corners || !SquareFits(next, size, canStand)) {
                break;
            }
            current = next;
            if (SquareFits(next, size, canStop)) {
                result.end = next;
            }
            for (auto dy = 0; dy < size; ++dy) {
                for (auto dx = 0; dx < size; ++dx) {
                    AppendUnique(result.swept, {GridPos{next.x + dx, next.y + dy}});
                }
            }
        }
        // Les cases du départ ne sont pas « traversées »
        std::erase_if(result.swept, [topLeft, size](const GridPos tile) {
            return tile.x >= topLeft.x && tile.x < topLeft.x + size && tile.y >= topLeft.y && tile.y < topLeft.y + size;
        });
        return result;
    }

}
