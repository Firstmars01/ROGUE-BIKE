// Module core.grid (implémentation).
module;
import std;

module core.grid;

import core.exceptions;

namespace core {

    GridPos Neighbour(const GridPos pos, const Direction direction) noexcept {
        switch (direction) {
            case Direction::Up:
                return GridPos{pos.x, pos.y - 1};
            case Direction::Down:
                return GridPos{pos.x, pos.y + 1};
            case Direction::Left:
                return GridPos{pos.x - 1, pos.y};
            case Direction::Right:
                return GridPos{pos.x + 1, pos.y};
        }
        return pos;
    }

    bool Contains(const std::vector<GridPos>& tiles, const GridPos pos) {
        return std::ranges::find(tiles, pos) != tiles.end();
    }

    void AppendUnique(std::vector<GridPos>& tiles, const std::vector<GridPos>& added) {
        for (const auto& tile : added) {
            if (!Contains(tiles, tile)) {
                tiles.push_back(tile);
            }
        }
    }

    Grid::Grid(const int width, const int height)
        : width{ValidateDimension(width)}, height{ValidateDimension(height)} {
        // assign() et non {} : avec {}, le vector prendrait les valeurs comme éléments
        tiles.assign(static_cast<std::size_t>(this->width) * static_cast<std::size_t>(this->height),
                     TileType::Empty);
    }

    int Grid::GetWidth() const noexcept {
        return width;
    }

    int Grid::GetHeight() const noexcept {
        return height;
    }

    bool Grid::IsInBounds(const GridPos pos) const noexcept {
        return IndexOf(pos).has_value();
    }

    std::optional<std::size_t> Grid::IndexOf(const GridPos pos) const noexcept {
        return CellIndex(width, height, pos);
    }

    std::optional<TileType> Grid::GetTile(const GridPos pos) const {
        // Hors de la grille : pas d'index, donc aucun accès au tableau
        const auto index = IndexOf(pos);
        if (!index) {
            return std::nullopt;
        }
        return tiles[*index];
    }

    bool Grid::SetTile(const GridPos pos, const TileType type) {
        const auto index = IndexOf(pos);
        if (!index) {
            return false;
        }
        tiles[*index] = type;
        return true;
    }

    bool Grid::IsWalkable(const GridPos pos) const {
        const auto tile = GetTile(pos);
        return tile == TileType::Floor || tile == TileType::Stairs;
    }

    const std::vector<TileType>& Grid::GetTiles() const noexcept {
        return tiles;
    }

    int Grid::ValidateDimension(const int value) {
        if (value <= 0) {
            throw GameException{"Les dimensions de la grille doivent etre strictement positives"};
        }
        return value;
    }

}
