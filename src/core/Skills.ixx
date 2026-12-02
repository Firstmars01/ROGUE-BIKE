// Module core.skills (interface) : progression des attaques du joueur pendant une partie.
// Les dégâts réellement infligés avec une attaque remplissent sa barre ; à chaque seuil, l'attaque gagne un rang
// et le joueur choisit un bonus parmi 3 tirés au hasard. Aucune dépendance graphique.
// Implémentation : Skills.cpp
module;
import std;

export module core.skills;

import core.attacks;

export namespace core {

    // Bonus d'amélioration d'une attaque (chacun au plus une fois par attaque)
    enum class SkillBonus {
        Damage,      // Dégâts augmentés
        Cooldown,    // Recharge plus courte
        Area,        // Zone d'effet plus grande
        Range,       // Portée plus longue
        Lock,        // Immobilisation plus courte
        Burn,        // Brûlure : dégâts en plus, répartis dans le temps
        Stun,        // Étourdissement : le compteur de frappe de l'adversaire est retardé
        Knockback,   // Recul : l'adversaire est poussé d'une case
        Lifesteal    // Vol de vie : une partie des dégâts est rendue en PV
    };

    // Tous les bonus, dans l'ordre de SkillBonus
    inline constexpr std::array<SkillBonus, 9> allSkillBonuses{
        SkillBonus::Damage, SkillBonus::Cooldown, SkillBonus::Area, SkillBonus::Range, SkillBonus::Lock,
        SkillBonus::Burn, SkillBonus::Stun, SkillBonus::Knockback, SkillBonus::Lifesteal
    };

    // Rangs : dégâts réels cumulés à atteindre pour les rangs 1, 2 et 3
    inline constexpr std::array<int, 3> rankThresholds{100, 300, 700};
    inline constexpr int maxSkillRank{static_cast<int>(rankThresholds.size())};
    // Nombre de bonus proposés à chaque passage de rang
    inline constexpr std::size_t upgradeOfferCount{3};

    // Valeurs des bonus (pourcentages entiers) et plafonds
    inline constexpr int damageBonusPercent{25};        // Dégâts +25 %
    inline constexpr int cooldownBonusPercent{25};      // Recharge -25 %
    inline constexpr Seconds minCooldown{0.2f};         // Recharge minimale
    inline constexpr int maxAreaRadius{3};              // Rayon de zone maximal
    inline constexpr int maxRange{6};                   // Portée maximale
    inline constexpr int lockBonusPercent{30};          // Immobilisation -30 %
    inline constexpr int burnPercent{30};               // Brûlure : 30 % des dégâts en plus...
    inline constexpr Seconds burnDuration{3.0f};        // ... répartis sur 3 s
    inline constexpr int burnTicks{6};                  // ... en 6 tranches (une toutes les 0,5 s)
    inline constexpr int maxBurnDamage{10000};          // Garde-fou : dégâts de brûlure en attente
    inline constexpr Seconds stunDelay{1.5f};           // Compteur de frappe retardé de 1,5 s
    inline constexpr int lifestealPercent{15};          // 15 % des dégâts rendus en PV

    // Renvoie percent % de value, arrondi vers zéro (value et percent positifs)
    constexpr int PercentOf(const int value, const int percent) noexcept {
        return value * percent / 100;
    }

    // Renvoie le rang atteint avec damage dégâts cumulés (0 à maxSkillRank)
    constexpr int RankForDamage(const int damage) noexcept {
        auto rank = 0;
        for (const auto threshold : rankThresholds) {
            rank += damage >= threshold ? 1 : 0;
        }
        return rank;
    }

    // Renvoie les dégâts de brûlure ajoutés à une frappe qui a retiré dealt PV (au total, sur burnDuration)
    constexpr int BurnDamageFor(const int dealt) noexcept {
        return PercentOf(dealt > 0 ? dealt : 0, burnPercent);
    }

    // Renvoie les PV rendus au joueur pour une frappe qui a retiré dealt PV
    constexpr int LifestealFor(const int dealt) noexcept {
        return PercentOf(dealt > 0 ? dealt : 0, lifestealPercent);
    }

    // Indique si bonus a un effet sur attack : pas de zone pour une attaque sur une seule case (ni au-delà du rayon
    // maximal), pas de portée pour une attaque centrée sur l'attaquant (ni au-delà de la portée maximale),
    // pas de recharge sous le minimum, pas d'immobilisation à réduire si elle est nulle
    bool IsApplicable(const SkillBonus bonus, const Attack& attack) noexcept;

    // Brûlure d'un adversaire : dégâts en attente, retirés en burnTicks tranches réparties sur burnDuration
    class Burn {
    public:
        // Ajoute total dégâts à la brûlure et la relance pour burnDuration (total <= 0 : sans effet)
        void Ignite(const int total) noexcept;

        // Fait avancer la brûlure de elapsed (durée négative ignorée) et renvoie les dégâts des tranches écoulées.
        // La dernière tranche reprend le reste : la somme des tranches est exactement le total.
        int Advance(const Seconds elapsed) noexcept;

        // Indique s'il reste des tranches à retirer
        bool IsActive() const noexcept;

    private:
        int damageLeft{0};
        int ticksLeft{0};
        Seconds clock{0.0f};   // Temps écoulé depuis la dernière tranche
    };

    // Progression d'une attaque : dégâts cumulés, rang et bonus choisis
    class SkillProgress {
    public:
        // Ajoute amount dégâts réels (valeur négative ignorée, cumul borné au dernier seuil).
        // Renvoie le nombre de rangs gagnés (chacun ouvre un choix de bonus).
        int AddDamage(const int amount) noexcept;

        // Renvoie les dégâts cumulés (au plus le dernier seuil)
        int GetDamage() const noexcept;

        // Renvoie le rang actuel (0 à maxSkillRank)
        int GetRank() const noexcept;

        // Renvoie l'avancement vers le rang suivant, de 0 à 1 (1 au rang maximal)
        float RankProgress() const noexcept;

        // Renvoie le nombre de bonus encore à choisir (rangs gagnés sans bonus choisi)
        int PendingChoices() const noexcept;

        // Indique si bonus a déjà été choisi
        bool Has(const SkillBonus bonus) const noexcept;

        // Ajoute bonus s'il reste un choix en attente et qu'il n'est pas déjà pris. Renvoie true s'il est ajouté.
        bool ApplyBonus(const SkillBonus bonus) noexcept;

    private:
        int damage{0};
        int chosenCount{0};
        std::array<bool, allSkillBonuses.size()> chosen{};
    };

    // Renvoie base modifiée par les bonus de progress qui changent ses caractéristiques
    // (dégâts, recharge, zone, portée, immobilisation), plafonds compris
    Attack EffectiveAttack(const Attack& base, const SkillProgress& progress) noexcept;

    // Tire au plus upgradeOfferCount bonus distincts, pas encore pris et applicables à base
    std::vector<SkillBonus> DrawOffers(const SkillProgress& progress, const Attack& base, std::mt19937& random);

}
