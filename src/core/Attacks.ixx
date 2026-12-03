// Module core.attacks (interface) : description des attaques (portée, zone, dégâts, temps),
// zones d'effet, ligne de vue et cooldowns. Aucune dépendance graphique.
// Implémentation : Attacks.cpp
module;
import std;

export module core.attacks;

import core.grid;

export namespace core {

    // Durée en secondes (temps réel)
    using Seconds = std::chrono::duration<float>;

    // Forme de la zone d'effet autour de la case visée
    enum class AreaShape {
        Single,  // La case visée seulement
        Cross,   // Croix : la case visée et radius cases dans les 4 directions
        Square   // Carré : toutes les cases à au plus radius cases (diagonales comprises)
    };

    // Identité d'une attaque (permet à l'interface de choisir son effet visuel)
    enum class AttackId {
        HelmetStrike,
        HornBlast,
        Molotov,
        KnifeStab,
        BatSwing,
        Shockwave,
        PackageSwing,
        Skid,
        ParcelThrow,
        BootKick,
        ChainWhip,
        Firecracker,
        HandlebarHit,
        MudSpray,
        Landing,
        BrassKnuckles,
        BottleThrow,
        SpikedBat,
        Wrench,
        EngineRoar,
        FuelCan,
        PoliceShot,
        CaneStrike,
        CarCharge
    };

    // Caractéristiques d'une attaque (données seulement)
    struct Attack {
        AttackId id;             // Identité de l'attaque
        std::string_view name;   // Nom affiché (sans accents : police raylib)
        int damage;              // Dégâts infligés à chaque cible de la zone
        int range;               // Distance maximale de la case visée (0 = centrée sur l'attaquant)
        AreaShape shape;         // Forme de la zone d'effet
        int radius;              // Taille de la zone d'effet
        Seconds cooldown;        // Délai avant de pouvoir réutiliser l'attaque
        Seconds lockDuration;    // Immobilisation de l'attaquant après l'attaque
    };

    // Attaques du joueur
    inline constexpr Attack helmetStrike{AttackId::HelmetStrike, "Coup de casque", 25, 1, AreaShape::Single, 0, Seconds{0.5f}, Seconds{1.0f}};
    inline constexpr Attack hornBlast{AttackId::HornBlast, "Klaxon", 20, 0, AreaShape::Square, 2, Seconds{3.0f}, Seconds{1.5f}};
    inline constexpr Attack molotov{AttackId::Molotov, "Cocktail", 40, 5, AreaShape::Cross, 1, Seconds{5.0f}, Seconds{2.0f}};

    // Attaques des autres personnages jouables : plus un personnage est rapide, moins il frappe fort,
    // et plus ses cooldowns et son immobilisation sont courts
    // Livreur en scooter (vitesse 7)
    inline constexpr Attack packageSwing{AttackId::PackageSwing, "Sac", 12, 1, AreaShape::Single, 0, Seconds{0.3f}, Seconds{0.3f}};
    inline constexpr Attack skid{AttackId::Skid, "Derapage", 10, 0, AreaShape::Square, 1, Seconds{1.5f}, Seconds{0.5f}};
    inline constexpr Attack parcelThrow{AttackId::ParcelThrow, "Colis lance", 18, 5, AreaShape::Single, 0, Seconds{2.0f}, Seconds{0.5f}};
    // Motarde (vitesse 6)
    inline constexpr Attack bootKick{AttackId::BootKick, "Botte", 15, 1, AreaShape::Single, 0, Seconds{0.4f}, Seconds{0.4f}};
    inline constexpr Attack chainWhip{AttackId::ChainWhip, "Chaine", 12, 0, AreaShape::Square, 1, Seconds{1.5f}, Seconds{0.6f}};
    inline constexpr Attack firecracker{AttackId::Firecracker, "Petard", 20, 4, AreaShape::Cross, 1, Seconds{3.0f}, Seconds{0.8f}};
    // Pilote de cross (vitesse 5)
    inline constexpr Attack handlebarHit{AttackId::HandlebarHit, "Guidon", 20, 1, AreaShape::Single, 0, Seconds{0.5f}, Seconds{0.6f}};
    inline constexpr Attack mudSpray{AttackId::MudSpray, "Gerbe de boue", 16, 3, AreaShape::Cross, 1, Seconds{2.5f}, Seconds{1.0f}};
    inline constexpr Attack landing{AttackId::Landing, "Atterrissage", 25, 0, AreaShape::Square, 1, Seconds{4.0f}, Seconds{1.0f}};
    // Membre de gang (vitesse 3)
    inline constexpr Attack brassKnuckles{AttackId::BrassKnuckles, "Poing americain", 35, 1, AreaShape::Single, 0, Seconds{0.7f}, Seconds{1.2f}};
    inline constexpr Attack bottleThrow{AttackId::BottleThrow, "Bouteille", 45, 4, AreaShape::Single, 0, Seconds{3.0f}, Seconds{1.5f}};
    inline constexpr Attack spikedBat{AttackId::SpikedBat, "Batte cloutee", 40, 0, AreaShape::Square, 1, Seconds{4.0f}, Seconds{1.5f}};
    // Biker à chopper (vitesse 2)
    inline constexpr Attack wrench{AttackId::Wrench, "Cle a molette", 45, 1, AreaShape::Single, 0, Seconds{1.0f}, Seconds{1.5f}};
    inline constexpr Attack engineRoar{AttackId::EngineRoar, "Moteur rugissant", 35, 0, AreaShape::Square, 2, Seconds{4.0f}, Seconds{2.0f}};
    inline constexpr Attack fuelCan{AttackId::FuelCan, "Bidon d'essence", 70, 4, AreaShape::Cross, 2, Seconds{7.0f}, Seconds{2.5f}};

    // Attaques des ennemis (toujours centrées sur eux) et du boss
    inline constexpr Attack knifeStab{AttackId::KnifeStab, "Couteau", 8, 0, AreaShape::Square, 1, Seconds{2.0f}, Seconds{0.0f}};
    inline constexpr Attack batSwing{AttackId::BatSwing, "Batte", 25, 0, AreaShape::Square, 2, Seconds{5.0f}, Seconds{0.0f}};
    inline constexpr Attack shockwave{AttackId::Shockwave, "Onde de choc", 40, 0, AreaShape::Square, 3, Seconds{4.0f}, Seconds{0.0f}};
    // Attaques des autres boss (zones particulières : voir core.bosses et core.bossPatterns)
    // Tir visé du policier : impact en carré de rayon 1 autour de la case verrouillée
    inline constexpr Attack policeShot{AttackId::PoliceShot, "Tir", 35, 0, AreaShape::Square, 1, Seconds{3.0f}, Seconds{0.0f}};
    inline constexpr Attack caneStrike{AttackId::CaneStrike, "Canne", 10, 0, AreaShape::Square, 1, Seconds{1.5f}, Seconds{0.0f}};
    inline constexpr Attack carCharge{AttackId::CarCharge, "Charge", 60, 0, AreaShape::Square, 1, Seconds{5.0f}, Seconds{0.0f}};

    // Renvoie la distance entre a et b en cases, diagonales comprises (distance de Tchebychev)
    int ChebyshevDistance(const GridPos a, const GridPos b) noexcept;

    // Indique si une ligne droite de from à to ne traverse que des cases praticables
    // (to compris, from exclu). Les murs et le vide bloquent la vue.
    bool HasLineOfSight(const Grid& grid, const GridPos from, const GridPos to);

    // Indique si attacker peut viser target avec attack : case praticable, en ligne de vue, et à portée
    // (une attaque de portée 0 ne vise que attacker ; une attaque à distance ne le vise jamais)
    bool IsInRange(const Grid& grid, const Attack& attack, const GridPos attacker, const GridPos target);

    // Renvoie les cases touchées par attack visant center : cases de la forme, praticables
    // et en ligne de vue depuis center (la zone ne traverse pas les murs)
    std::vector<GridPos> AffectedTiles(const Grid& grid, const Attack& attack, const GridPos center);

    // Compte à rebours en secondes (prêt quand il atteint 0)
    class Cooldown {
    public:
        // Fait avancer le temps de elapsed (une durée négative est ignorée, le temps restant s'arrête à 0)
        void Update(const Seconds elapsed) noexcept;

        // Indique si le compte à rebours est terminé
        bool IsReady() const noexcept;

        // Relance le compte à rebours pour duration (une durée négative le rend prêt)
        void Restart(const Seconds duration) noexcept;

        // Ajoute extra au temps restant (une durée négative est ignorée)
        void Extend(const Seconds extra) noexcept;

        // Renvoie le temps restant (0 si prêt)
        Seconds Remaining() const noexcept;

    private:
        Seconds remaining{0.0f};
    };

}
