// Module core.characters (implémentation).
module;
import std;

module core.characters;

namespace core {

    Biker::Biker(const GridPos start) : PlayableCharacter<Biker>{start} {}

    DeliveryRider::DeliveryRider(const GridPos start) : PlayableCharacter<DeliveryRider>{start} {}

    FemaleBiker::FemaleBiker(const GridPos start) : PlayableCharacter<FemaleBiker>{start} {}

    MotocrossRider::MotocrossRider(const GridPos start) : PlayableCharacter<MotocrossRider>{start} {}

    GangMember::GangMember(const GridPos start) : PlayableCharacter<GangMember>{start} {}

    ChopperBiker::ChopperBiker(const GridPos start) : PlayableCharacter<ChopperBiker>{start} {}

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
