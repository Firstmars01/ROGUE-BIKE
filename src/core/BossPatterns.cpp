// Module core.bossPatterns (implémentation).
module;
import std;

module core.bossPatterns;

namespace core {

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

}
