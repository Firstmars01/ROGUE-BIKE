// Module ui.animation (implémentation).
module;
import std;

module ui.animation;

namespace ui {

    namespace {
        constexpr float fullTurn{2.0f * std::numbers::pi_v<float>};

        // Renvoie la part (0 à 1) de period déjà écoulée à l'instant time, décalée de shift (0 à 1)
        float Cycle(const core::Seconds time, const core::Seconds period, const float shift) {
            const auto turns = time / period + shift;
            return turns - std::floor(turns);
        }
    }

    Pose IdlePose(const core::Seconds clock, const core::EntityId id) {
        const auto shift = static_cast<float>(id % idlePhases) / static_cast<float>(idlePhases);
        // Balancement : 0 en bas, bobHeight en haut ; respiration : étirement autour de 1
        const auto bob = 0.5f - 0.5f * std::cos(fullTurn * Cycle(clock, bobPeriod, shift));
        const auto breath = std::sin(fullTurn * Cycle(clock, breathPeriod, shift));
        return Pose{bobHeight * bob, 1.0f + breathAmount * breath, 0.0f};
    }

    float MotionTilt(const Motion& motion) {
        const auto dx = motion.to.x - motion.from.x;
        const auto direction = dx > 0.0f ? 1.0f : (dx < 0.0f ? -1.0f : 0.0f);
        return tiltDegrees * direction * std::sin(std::numbers::pi_v<float> * MotionProgress(motion));
    }

    ScreenPos FollowStep(const ScreenPos current, const ScreenPos target, const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return current;
        }
        // Part du chemin parcourue pendant elapsed (ne dépend pas du nombre d'images par seconde)
        const auto part = 1.0f - std::exp(-(elapsed / cameraLag));
        const auto next = ScreenPos{current.x + (target.x - current.x) * part, current.y + (target.y - current.y) * part};
        const auto remaining = std::hypot(target.x - next.x, target.y - next.y);
        return remaining < cameraSnapDistance ? target : next;
    }

    void RevealFade::Start(const std::vector<core::GridPos>& tiles) {
        for (const auto tile : tiles) {
            revealing.push_back(RevealingTile{tile, core::Seconds{0.0f}});
        }
    }

    void RevealFade::Update(const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return;
        }
        for (auto& entry : revealing) {
            entry.age += elapsed;
        }
        std::erase_if(revealing, [](const RevealingTile& entry) { return entry.age >= revealDuration; });
    }

    const std::vector<RevealingTile>& RevealFade::GetRevealing() const noexcept {
        return revealing;
    }

    void RevealFade::Clear() noexcept {
        revealing.clear();
    }

    void CameraFollow::Follow(const ScreenPos target, const core::Seconds elapsed) {
        focus = focus ? FollowStep(*focus, target, elapsed) : target;
    }

    ScreenPos CameraFollow::FocusOr(const ScreenPos fallback) const noexcept {
        return focus.value_or(fallback);
    }

    void CameraFollow::Clear() noexcept {
        focus.reset();
    }

    Animator::Animator(const ScreenPos origin) : origin{origin} {}

    void Animator::Track(const core::EntityId id, const core::GridPos tile, const MotionKind kind) {
        if (id == 0) {
            return;
        }
        const auto found = entities.find(id);
        if (found == entities.end()) {
            entities.emplace(id, Tracked{tile, std::nullopt, false, std::nullopt});   // première fois : affichée sur sa case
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

    void Animator::Recoil(const core::EntityId id, const ScreenPos from, const core::Seconds delay) {
        const auto found = entities.find(id);
        if (found == entities.end()) {
            return;
        }
        // Direction : du coup vers l'entité (centre de sa case réelle)
        const auto at = GridToScreen(found->second.tile, origin);
        const auto length = std::hypot(at.x - from.x, at.y - from.y);
        if (length < 0.01f) {
            return;
        }
        const auto start = delay > core::Seconds{0.0f} ? -delay : core::Seconds{0.0f};
        found->second.knock = Knock{ScreenPos{(at.x - from.x) / length, (at.y - from.y) / length}, start};
    }

    void Animator::Update(const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return;
        }
        // Horloge du repos bornée : les postures se répètent toutes les breathPeriod
        clock = core::Seconds{std::fmod((clock + elapsed).count(), breathPeriod.count())};
        for (auto& entry : entities) {
            auto& tracked = entry.second;
            if (tracked.motion) {
                tracked.motion->elapsed += elapsed;
                if (tracked.motion->elapsed >= tracked.motion->duration) {
                    tracked.motion.reset();   // arrivée
                }
            }
            if (tracked.knock) {
                tracked.knock->elapsed += elapsed;
                if (tracked.knock->elapsed >= recoilDuration) {
                    tracked.knock.reset();    // revenue en place
                }
            }
        }
    }

    void Animator::Retain(const std::vector<core::EntityId>& alive) {
        std::erase_if(entities, [&alive](const auto& entry) { return std::ranges::find(alive, entry.first) == alive.end(); });
    }

    void Animator::Clear() noexcept {
        entities.clear();
        clock = core::Seconds{0.0f};
    }

    ScreenPos Animator::PositionOf(const core::EntityId id, const ScreenPos fallback) const {
        const auto found = entities.find(id);
        if (found == entities.end()) {
            return fallback;
        }
        const auto& tracked = found->second;
        const auto base = tracked.motion ? MotionPosition(*tracked.motion) : fallback;
        if (!tracked.knock) {
            return base;
        }
        const auto distance = RecoilDistance(tracked.knock->elapsed);
        return ScreenPos{base.x + tracked.knock->direction.x * distance, base.y + tracked.knock->direction.y * distance};
    }

    Pose Animator::PoseOf(const core::EntityId id) const {
        const auto found = entities.find(id);
        if (found != entities.end() && found->second.motion) {
            return Pose{0.0f, 1.0f, MotionTilt(*found->second.motion)};
        }
        return IdlePose(clock, id);
    }

    bool Animator::IsMoving(const core::EntityId id) const {
        const auto found = entities.find(id);
        return found != entities.end() && found->second.motion.has_value();
    }

}
