// Module ui.scene (implémentation).
module;
#include <cassert>
import std;

module ui.scene;

namespace ui {

    // Parenthèses : constructeur « taille, valeur » des vecteurs, et non une liste d'éléments
    SceneIndex::SceneIndex(const SceneView& scene)
        : width{scene.dungeon.grid.GetWidth()},
          height{scene.dungeon.grid.GetHeight()},
          layers(Size()),
          important(Size(), false),
          corridor(Size(), false),
          occupants(Size()) {
        MarkLayers(scene);
        MarkCorridors(scene.dungeon);
        MarkOccupants(scene);
    }

    const TileLayers& SceneIndex::LayersAt(const core::GridPos pos) const {
        return layers[IndexInside(pos)];
    }

    bool SceneIndex::IsImportant(const core::GridPos pos) const {
        const auto index = IndexOf(pos);
        return index && important[*index];
    }

    bool SceneIndex::IsCorridor(const core::GridPos pos) const {
        const auto index = IndexOf(pos);
        return index && corridor[*index];
    }

    std::optional<Occupant> SceneIndex::OccupantAt(const core::GridPos pos) const {
        return occupants[IndexInside(pos)];
    }

    bool SceneIndex::HidesCorridor(const core::GridPos building) const {
        return CoversAny(building, &SceneIndex::IsCorridor);
    }

    bool SceneIndex::HidesImportant(const core::GridPos building) const {
        return CoversAny(building, &SceneIndex::IsImportant);
    }

    std::size_t SceneIndex::Size() const noexcept {
        return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }

    std::optional<std::size_t> SceneIndex::IndexOf(const core::GridPos pos) const noexcept {
        return core::CellIndex(width, height, pos);
    }

    std::size_t SceneIndex::IndexInside(const core::GridPos pos) const {
        const auto index = IndexOf(pos);
        assert(index.has_value());
        return *index;
    }

    bool SceneIndex::CoversAny(const core::GridPos building, bool (SceneIndex::* const test)(core::GridPos) const) const {
        // Cases derrière l'immeuble, jusqu'à buildingRowsCovered rangées
        for (auto i = 0; i <= buildingRowsCovered; ++i) {
            for (auto j = 0; j <= buildingRowsCovered; ++j) {
                const auto behind = core::GridPos{building.x - i, building.y - j};
                if (Covers(building, behind) && (this->*test)(behind)) {
                    return true;
                }
            }
        }
        return false;
    }

    void SceneIndex::Mark(const std::vector<core::GridPos>& tiles, bool TileLayers::* const member) {
        for (const auto& tile : tiles) {
            if (const auto index = IndexOf(tile)) {
                layers[*index].*member = true;
            }
        }
    }

    void SceneIndex::MarkLayers(const SceneView& scene) {
        Mark(scene.reachableTiles, &TileLayers::reachable);
        Mark(scene.attackTargets, &TileLayers::attackTarget);
        Mark(scene.dangerTiles, &TileLayers::danger);
        Mark(scene.attackArea, &TileLayers::attackArea);
        if (scene.hoveredTile) {
            Mark({*scene.hoveredTile}, &TileLayers::hovered);
            MarkImportant(*scene.hoveredTile);
        }
    }

    void SceneIndex::MarkCorridors(const core::Dungeon& dungeon) {
        // Cases des salles, puis rues = cases praticables restantes
        auto inRoom = std::vector<bool>(Size(), false);
        for (const auto& room : dungeon.rooms) {
            for (const auto& tile : room.Tiles()) {
                if (const auto index = IndexOf(tile)) {
                    inRoom[*index] = true;
                }
            }
        }
        for (auto y = 0; y < height; ++y) {
            for (auto x = 0; x < width; ++x) {
                const auto pos = core::GridPos{x, y};
                const auto index = IndexInside(pos);
                corridor[index] = !inRoom[index] && dungeon.grid.IsWalkable(pos);
            }
        }
    }

    void SceneIndex::MarkOccupants(const SceneView& scene) {
        Place(scene.player.GetPosition(), Occupant{OccupantKind::Player, 0});
        for (auto index = std::size_t{0}; index < scene.enemies.size(); ++index) {
            Place(scene.enemies[index]->GetPosition(), Occupant{OccupantKind::Enemy, index});
        }
        for (auto index = std::size_t{0}; index < scene.civilians.size(); ++index) {
            Place(scene.civilians[index].GetPosition(), Occupant{OccupantKind::Civilian, index});
        }
        if (scene.boss) {
            // Toutes ses cases sont importantes ; il est dessiné après la dernière
            const auto tiles = scene.boss->OccupiedTiles();
            std::ranges::for_each(tiles, [this](const core::GridPos tile) { MarkImportant(tile); });
            Place(tiles.back(), Occupant{OccupantKind::Boss, 0});
        }
    }

    void SceneIndex::Place(const core::GridPos pos, const Occupant occupant) {
        if (const auto index = IndexOf(pos)) {
            occupants[*index] = occupant;
            important[*index] = true;
        }
    }

    void SceneIndex::MarkImportant(const core::GridPos pos) {
        if (const auto index = IndexOf(pos)) {
            important[*index] = true;
        }
    }

}
