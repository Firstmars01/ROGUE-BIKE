// Module ui.animation (implémentation).
module;
import std;

module ui.animation;

namespace ui {

    Animator::Animator(const ScreenPos origin) : origin{origin} {}

    void Animator::Track(const core::EntityId id, const core::GridPos tile, const MotionKind kind) {
        if (id == 0) {
            return;
        }
        const auto found = entities.find(id);
        if (found == entities.end()) {
            entities.emplace(id, Tracked{tile, std::nullopt, false});   // première fois : affichée sur sa case
            return;
        }
        auto& tracked = found->second;
        if (tracked.tile == tile) {
            return;
        }
        // Nouveau mouvement depuis la position affichée (un mouvement en cours est repris là où il en est)
        const auto from = tracked.motion ? MotionPosition(*tracked.motion) : GridToScreen(tracked.tile, origin);
        const auto actualKind = tracked.dashNext ? MotionKind::Dash : kind;
        const auto tiles = core::ChebyshevDistance(tracked.tile, tile);
        tracked.motion = Motion{from, GridToScreen(tile, origin), actualKind, MotionDuration(actualKind, tiles),
                                core::Seconds{0.0f}};
        tracked.tile = tile;
        tracked.dashNext = false;
    }

    void Animator::ExpectDash(const core::EntityId id) {
        if (const auto found = entities.find(id); found != entities.end()) {
            found->second.dashNext = true;
        }
    }

    void Animator::Update(const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return;
        }
        for (auto& entry : entities) {
            auto& tracked = entry.second;
            if (tracked.motion) {
                tracked.motion->elapsed += elapsed;
                if (tracked.motion->elapsed >= tracked.motion->duration) {
                    tracked.motion.reset();   // arrivée
                }
            }
        }
    }

    void Animator::Retain(const std::vector<core::EntityId>& alive) {
        std::erase_if(entities, [&alive](const auto& entry) { return std::ranges::find(alive, entry.first) == alive.end(); });
    }

    void Animator::Clear() noexcept {
        entities.clear();
    }

    ScreenPos Animator::PositionOf(const core::EntityId id, const ScreenPos fallback) const {
        const auto found = entities.find(id);
        if (found == entities.end() || !found->second.motion) {
            return fallback;
        }
        return MotionPosition(*found->second.motion);
    }

    bool Animator::IsMoving(const core::EntityId id) const {
        const auto found = entities.find(id);
        return found != entities.end() && found->second.motion.has_value();
    }

}
