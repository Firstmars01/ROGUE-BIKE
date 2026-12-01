// Module core.characters (implémentation).
module;
import std;

module core.characters;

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

    MoveStyle Biker::GetMoveStyle() const noexcept {
        return MoveStyle::Walk;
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

    MoveStyle DeliveryRider::GetMoveStyle() const noexcept {
        return MoveStyle::Diagonals;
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

    MoveStyle FemaleBiker::GetMoveStyle() const noexcept {
        return MoveStyle::StraightLines;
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

    MoveStyle MotocrossRider::GetMoveStyle() const noexcept {
        return MoveStyle::Jump;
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

    MoveStyle GangMember::GetMoveStyle() const noexcept {
        return MoveStyle::Walk;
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

    MoveStyle ChopperBiker::GetMoveStyle() const noexcept {
        return MoveStyle::StraightLines;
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
