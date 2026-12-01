// Module core.characters (implémentation).
module;
import std;

module core.characters;

import core.pathfinding;

namespace core {

    // ----- Motard -----

    Biker::Biker(const GridPos start) : Player{start} {}

    std::string Biker::GetName() const {
        return "Motard";
    }

    int Biker::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& Biker::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> Biker::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return ReachableTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Livreur -----

    DeliveryRider::DeliveryRider(const GridPos start) : Player{start} {}

    std::string DeliveryRider::GetName() const {
        return "Livreur";
    }

    int DeliveryRider::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& DeliveryRider::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> DeliveryRider::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return DiagonalTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Motarde -----

    FemaleBiker::FemaleBiker(const GridPos start) : Player{start} {}

    std::string FemaleBiker::GetName() const {
        return "Motarde";
    }

    int FemaleBiker::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& FemaleBiker::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> FemaleBiker::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return StraightLineTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Pilote de cross -----

    MotocrossRider::MotocrossRider(const GridPos start) : Player{start} {}

    std::string MotocrossRider::GetName() const {
        return "Pilote de cross";
    }

    int MotocrossRider::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& MotocrossRider::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> MotocrossRider::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return JumpTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Membre de gang -----

    GangMember::GangMember(const GridPos start) : Player{start} {}

    std::string GangMember::GetName() const {
        return "Membre de gang";
    }

    int GangMember::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& GangMember::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> GangMember::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return ReachableTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Biker -----

    ChopperBiker::ChopperBiker(const GridPos start) : Player{start} {}

    std::string ChopperBiker::GetName() const {
        return "Biker";
    }

    int ChopperBiker::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& ChopperBiker::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> ChopperBiker::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return StraightLineTiles(grid, GetPosition(), speed, obstacles);
    }

    // ----- Création -----

    std::unique_ptr<Player> MakePlayer(const CharacterKind kind, const GridPos start) {
        switch (kind) {
            case CharacterKind::Biker:
                return std::make_unique<Biker>(start);
            case CharacterKind::GangMember:
                return std::make_unique<GangMember>(start);
            case CharacterKind::ChopperBiker:
                return std::make_unique<ChopperBiker>(start);
            case CharacterKind::MotocrossRider:
                return std::make_unique<MotocrossRider>(start);
            case CharacterKind::FemaleBiker:
                return std::make_unique<FemaleBiker>(start);
            case CharacterKind::DeliveryRider:
                return std::make_unique<DeliveryRider>(start);
        }
        return std::make_unique<Biker>(start);   // valeur hors de l'énumération : personnage par défaut
    }

}
