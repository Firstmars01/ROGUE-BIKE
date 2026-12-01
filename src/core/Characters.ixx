// Module core.characters (interface) : les 6 personnages jouables, classes dérivées de Player.
// Chacun définit son nom, sa vitesse, ses 3 attaques et la forme de sa zone de déplacement
// (plus il est rapide, moins il frappe fort). Implémentation : Characters.cpp
module;
import std;

export module core.characters;

import core.grid;
import core.attacks;
import core.entities;
import core.pathfinding;

export namespace core {

    // Motard (personnage par défaut) : vitesse moyenne, se déplace en marchant
    class Biker final : public Player {
    public:
        static constexpr int speed{4};
        static constexpr std::array<Attack, attackCount> attacks{helmetStrike, hornBlast, molotov};

        // Crée le personnage sur la case start
        explicit Biker(const GridPos start);

        // Renvoie "Motard"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::Walk (marche : cases atteignables en au plus speed pas, murs et obstacles contournés)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Livreur en scooter : le plus rapide, frappe faiblement, se déplace en diagonale
    class DeliveryRider final : public Player {
    public:
        static constexpr int speed{7};
        static constexpr std::array<Attack, attackCount> attacks{packageSwing, skid, parcelThrow};

        // Crée le personnage sur la case start
        explicit DeliveryRider(const GridPos start);

        // Renvoie "Livreur"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::Diagonals (diagonales : jusqu'à speed cases dans les 4 diagonales, arrêt avant un mur ou un obstacle)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Motarde : rapide, frappe peu, fonce en ligne droite
    class FemaleBiker final : public Player {
    public:
        static constexpr int speed{6};
        static constexpr std::array<Attack, attackCount> attacks{bootKick, chainWhip, firecracker};

        // Crée le personnage sur la case start
        explicit FemaleBiker(const GridPos start);

        // Renvoie "Motarde"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::StraightLines (lignes droites : jusqu'à speed cases dans les 4 directions, arrêt avant un mur ou un obstacle)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Pilote de cross : assez rapide, saute par-dessus les obstacles
    class MotocrossRider final : public Player {
    public:
        static constexpr int speed{5};
        static constexpr std::array<Attack, attackCount> attacks{handlebarHit, mudSpray, landing};

        // Crée le personnage sur la case start
        explicit MotocrossRider(const GridPos start);

        // Renvoie "Pilote de cross"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::Jump (saut : toute case libre à au plus speed cases, par-dessus les entités, jamais à travers un mur)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Membre de gang : lent, frappe fort, se déplace en marchant
    class GangMember final : public Player {
    public:
        static constexpr int speed{3};
        static constexpr std::array<Attack, attackCount> attacks{brassKnuckles, bottleThrow, spikedBat};

        // Crée le personnage sur la case start
        explicit GangMember(const GridPos start);

        // Renvoie "Membre de gang"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::Walk (marche : cases atteignables en au plus speed pas, murs et obstacles contournés)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Biker à chopper : le plus lent, frappe le plus fort, fonce en ligne droite
    class ChopperBiker final : public Player {
    public:
        static constexpr int speed{2};
        static constexpr std::array<Attack, attackCount> attacks{wrench, engineRoar, fuelCan};

        // Crée le personnage sur la case start
        explicit ChopperBiker(const GridPos start);

        // Renvoie "Biker"
        std::string GetName() const override;

        // Renvoie speed
        int GetSpeed() const noexcept override;

        // Renvoie attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override;

        // Renvoie MoveStyle::StraightLines (lignes droites : jusqu'à speed cases dans les 4 directions, arrêt avant un mur ou un obstacle)
        MoveStyle GetMoveStyle() const noexcept override;
    };

    // Personnages jouables (choix du menu de démarrage), du plus lent au plus rapide après le motard par défaut
    enum class CharacterKind {
        Biker,
        GangMember,
        ChopperBiker,
        MotocrossRider,
        FemaleBiker,
        DeliveryRider
    };

    // Tous les personnages, dans l'ordre du menu (le motard, choix par défaut, en premier)
    inline constexpr std::array<CharacterKind, 6> allCharacters{
        CharacterKind::Biker, CharacterKind::GangMember, CharacterKind::ChopperBiker,
        CharacterKind::MotocrossRider, CharacterKind::FemaleBiker, CharacterKind::DeliveryRider
    };

    // Crée le personnage kind sur la case start
    std::unique_ptr<Player> MakePlayer(const CharacterKind kind, const GridPos start);

}
