// Module core.wander (implémentation).
module;
import std;

module core.wander;

namespace core {

    std::vector<GridPos> WanderOptions(const Grid& grid, const Room& room, const GridPos from,
                                       const std::vector<GridPos>& taken) {
        auto options = std::vector<GridPos>{};
        for (const auto direction : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
            const auto next = Neighbour(from, direction);
            if (room.Contains(next) && grid.GetTile(next) == TileType::Floor
                && std::ranges::find(taken, next) == taken.end()) {
                options.push_back(next);
            }
        }
        return options;
    }

    GridPos ChooseWanderStep(const Grid& grid, const Room& room, const GridPos from,
                             const std::vector<GridPos>& taken, std::mt19937& random) {
        const auto options = WanderOptions(grid, room, from, taken);
        if (options.empty()) {
            return from;
        }
        return options[std::uniform_int_distribution<std::size_t>{0, options.size() - 1}(random)];
    }

}
