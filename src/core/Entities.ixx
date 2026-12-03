// Module core.entities (interface) : entités du jeu.
// Entity (abstraite) -> Player (abstraite, personnages dans core.characters) ; Entity -> Civilian ; Entity -> Hostile (abstraite, attaque à compteur,
// étourdissement et brûlure) -> Enemy (et Boss, dans core.bosses). Le joueur garde la progression de ses attaques (core.skills).
// Implémentation : Entities.cpp
module;
import std;

export module core.entities;

import core.grid;
import core.attacks;
import core.pathfinding;
import core.skills;

export namespace core {

    // Identifiant d'une entité dans sa partie (0 : pas encore attribué). Il ne change jamais, même quand
    // l'entité bouge ou que les autres meurent : l'interface s'en sert pour suivre chaque entité (animations).
    using EntityId = std::uint32_t;

    // Entité de la grille : identifiant, position et points de vie (classe abstraite)
    class Entity {
    public:
        virtual ~Entity() = default;

        // Renvoie l'identifiant de l'entité (0 tant que la partie ne l'a pas attribué)
        EntityId GetId() const noexcept;

        // Attribue l'identifiant id (appelé par la partie à la création de l'entité). Une seule fois :
        // un identifiant déjà attribué ne change plus, et 0 est ignoré.
        void AssignId(const EntityId id) noexcept;

        // Renvoie la case occupée
        GridPos GetPosition() const noexcept;

        // Place l'entité sur position (sans vérifier la grille)
        void SetPosition(const GridPos position) noexcept;

        // Renvoie les points de vie actuels
        int GetHealth() const noexcept;

        // Renvoie les points de vie maximum (ceux du départ)
        int GetMaxHealth() const noexcept;

        // Indique s'il reste des points de vie
        bool IsAlive() const noexcept;

        // Retire amount PV (valeur négative ignorée, PV bornés à 0)
        void TakeDamage(const int amount) noexcept;

        // Rend amount PV à une entité vivante (valeur négative ignorée, PV bornés au maximum)
        void Heal(const int amount) noexcept;

        // Nom affichable, défini par chaque classe dérivée
        virtual std::string GetName() const = 0;

    protected:
        // health doit être > 0, sinon lève GameException
        Entity(const GridPos position, const int health);

        // Copie et déplacement réservés aux classes dérivées (évite le découpage d'objet)
        Entity(const Entity&) = default;
        Entity& operator=(const Entity&) = default;
        Entity(Entity&&) = default;
        Entity& operator=(Entity&&) = default;

    private:
        EntityId id{0};
        GridPos position{};
        int health{};
        int maxHealth{};
    };

    // Personnage jouable (classe abstraite) : 3 attaques à cooldown, une immobilisation après chaque attaque
    // et un délai entre deux déplacements dans les salles occupées. Chaque personnage (classe dérivée)
    // définit sa vitesse, ses attaques et la forme de sa zone de déplacement. Chaque attaque progresse
    // (rangs et bonus, voir core.skills) : le jeu utilise toujours l'attaque améliorée.
    class Player : public Entity {
    public:
        static constexpr int startHealth{100};
        static constexpr std::size_t attackCount{3};             // Nombre d'attaques de chaque personnage
        static constexpr Seconds moveDelay{0.6f};                 // Délai entre deux déplacements en combat

        // Progression des attaques, dans l'ordre de GetAttacks (conservée d'un étage à l'autre)
        using Skills = std::array<SkillProgress, attackCount>;

        // Renvoie la vitesse (portée d'un déplacement, en cases)
        virtual int GetSpeed() const noexcept = 0;

        // Renvoie les attaques du personnage
        virtual const std::array<Attack, attackCount>& GetAttacks() const noexcept = 0;

        // Renvoie la forme de la zone de déplacement du personnage
        virtual MoveStyle GetMoveStyle() const noexcept = 0;

        // Renvoie l'attaque index avec les bonus de sa progression, ou std::nullopt si index est invalide
        std::optional<Attack> GetEffectiveAttack(const std::size_t index) const noexcept;

        // Renvoie la progression des attaques
        const Skills& GetSkills() const noexcept;

        // Remplace la progression des attaques (reprise de l'étage précédent)
        void SetSkills(const Skills& carried) noexcept;

        // Crédite amount dégâts réels à l'attaque index (index invalide ou valeur négative : sans effet).
        // Renvoie le nombre de rangs gagnés.
        int AddSkillDamage(const std::size_t index, const int amount) noexcept;

        // Ajoute bonus à l'attaque index s'il reste un choix en attente et que le bonus n'est pas déjà pris.
        // Renvoie true s'il est ajouté.
        bool ApplySkillBonus(const std::size_t index, const SkillBonus bonus) noexcept;

        // Renvoie les cases où le personnage peut aller en un déplacement depuis sa position
        // (zone de forme GetMoveStyle et de portée GetSpeed), sans s'arrêter sur une case de obstacles
        std::vector<GridPos> MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const;

        // Fait avancer les cooldowns, l'immobilisation et le délai de déplacement de elapsed
        void Update(const Seconds elapsed) noexcept;

        // Indique si le joueur est immobilisé (juste après une attaque)
        bool IsLocked() const noexcept;

        // Indique si l'attaque index existe et si son cooldown est terminé
        bool CanUseAttack(const std::size_t index) const noexcept;

        // Lance l'attaque index si possible : relance son cooldown et immobilise le joueur
        // (durées de l'attaque améliorée).
        // Renvoie true si l'attaque est lancée (l'application des dégâts est faite par le jeu).
        bool TryUseAttack(const std::size_t index) noexcept;

        // Renvoie le temps restant avant de pouvoir réutiliser l'attaque index (0 si index invalide)
        Seconds AttackCooldownRemaining(const std::size_t index) const noexcept;

        // Se téléporte sur target si elle fait partie de MoveTiles. Refusé si le joueur est immobilisé,
        // ou si inCombat et que le délai de déplacement n'est pas écoulé (il est alors relancé).
        // Renvoie true si le joueur s'est déplacé.
        bool TryMoveTo(const Grid& grid, const GridPos target, const std::vector<GridPos>& obstacles,
                       const bool inCombat);

    protected:
        // Crée le personnage sur la case start, avec startHealth PV
        explicit Player(const GridPos start);

    private:
        std::array<Cooldown, attackCount> attackCooldowns{};
        Cooldown lock{};
        Cooldown moveCooldown{};
        Skills skills{};
    };

    // Civil (joggeur) : n'attaque jamais, avance d'une case toutes les moveDelay, peut être blessé
    // par le joueur comme par les adversaires
    class Civilian final : public Entity {
    public:
        static constexpr int startHealth{30};
        static constexpr Seconds moveDelay{0.8f};   // Temps entre deux pas

        // Civil en position, avec startHealth PV ; firstStep : délai avant son premier pas
        // (différent pour chaque civil, pour qu'ils ne bougent pas tous en même temps)
        Civilian(const GridPos position, const Seconds firstStep);

        // Renvoie "Joggeur"
        std::string GetName() const override;

        // Fait avancer le délai avant le prochain pas
        void Update(const Seconds elapsed) noexcept;

        // Indique si le civil peut faire un pas
        bool IsReadyToMove() const noexcept;

        // Relance le délai après un pas (ou une tentative bloquée)
        void RestartMove() noexcept;

    private:
        Cooldown stepCooldown{};
    };

    // Ce que voit un adversaire au moment de frapper : la grille, et les cases où il peut se poser
    // (sol libre de sa salle, jamais la sortie ; fourni par la partie)
    struct StrikeContext {
        const Grid& grid;
        std::function<bool(GridPos)> canStand;
        GridPos playerTile{};   // Case du joueur au moment de la frappe
    };

    // Adversaire immobile qui frappe sa zone à intervalle régulier une fois activé (classe abstraite)
    class Hostile : public Entity {
    public:
        // Renvoie l'attaque utilisée
        const Attack& GetAttackType() const noexcept;

        // Renvoie la distance au joueur visée quand l'adversaire saute après une frappe
        int GetPreferredDistance() const noexcept;

        // Indique si le compteur tourne (le joueur est entré dans sa salle)
        bool IsActive() const noexcept;

        // Active l'adversaire et lance son compteur pour StrikeCooldown (sans effet s'il est déjà actif)
        void Activate() noexcept;

        // Fait avancer le compteur de elapsed s'il est actif
        void Update(const Seconds elapsed) noexcept;

        // Indique si l'adversaire est actif et que son compteur est arrivé à 0
        bool IsReadyToStrike() const noexcept;

        // Relance le compteur après une frappe, pour StrikeCooldown
        void Rearm() noexcept;

        // Renvoie le temps restant avant la prochaine frappe
        Seconds TimeBeforeStrike() const noexcept;

        // Étourdissement : retarde la prochaine frappe de delay si l'adversaire est actif (durée négative ignorée)
        void Delay(const Seconds delay) noexcept;

        // Met le feu à l'adversaire : total PV retirés par tranches (voir core::Burn) ;
        // source : index de l'attaque du joueur à qui ces dégâts sont crédités
        void Ignite(const int total, const std::size_t source) noexcept;

        // Fait avancer la brûlure de elapsed et renvoie les PV à retirer maintenant (0 s'il ne brûle pas)
        int AdvanceBurn(const Seconds elapsed) noexcept;

        // Renvoie l'index de l'attaque du joueur à l'origine de la brûlure
        std::size_t GetBurnSource() const noexcept;

        // Renvoie les cases occupées (une seule par défaut)
        virtual std::vector<GridPos> OccupiedTiles() const;

        // Renvoie les cases de la prochaine frappe (par défaut : zone de son attaque autour de chacune
        // de ses cases, murs respectés). Les boss peuvent avoir leur propre patron.
        virtual std::vector<GridPos> StrikeArea(const StrikeContext& context) const;

        // Renvoie la case visée par la prochaine frappe (par défaut : sa propre position ; le policier vise
        // la case verrouillée). Sert aux effets visuels (trajet de la balle).
        virtual GridPos StrikeTarget() const noexcept;

        // Renvoie le délai entre deux frappes (par défaut : celui de son attaque ; plus court en deuxième phase
        // pour certains boss)
        virtual Seconds StrikeCooldown() const noexcept;

        // Renvoie la position où l'adversaire finit après sa frappe, ou std::nullopt s'il saute comme d'habitude
        // (par défaut ; la voiture finit sa charge contre le mur)
        virtual std::optional<GridPos> PositionAfterStrike(const StrikeContext& context) const;

        // Renvoie les dégâts de la prochaine frappe (par défaut : ceux de son attaque)
        virtual int StrikeDamage() const noexcept;

        // Le compteur de frappe vient de démarrer ou de repartir ; target : case du joueur à cet instant
        // (par défaut : rien ; le policier la verrouille pour son tir visé)
        virtual void OnCountdownStart(const GridPos target) noexcept;

        // Appelé après chaque frappe ; hitPlayer : la frappe a touché le joueur (par défaut : rien)
        virtual void AfterStrike(const bool hitPlayer) noexcept;

    protected:
        // attack : attaque utilisée à chaque fin de compteur ;
        // preferredDistance : distance au joueur visée après chaque saut
        Hostile(const GridPos position, const int health, const Attack& attack, const int preferredDistance);

    private:
        Attack attack;
        int preferredDistance;
        Cooldown countdown{};
        bool active{false};
        Burn burn{};
        std::size_t burnSource{0};
    };

    // Type d'ennemi, tiré au hasard à la génération
    enum class EnemyKind {
        Fast,   // Couteau : petite zone, peu de dégâts, cooldown court
        Heavy   // Batte : grande zone, beaucoup de dégâts, cooldown long
    };

    // Renvoie value augmentée de 10 % par étage après le premier (étage 1 : value ; étage 3 : value x 1,2).
    // Un étage < 1 compte comme l'étage 1.
    constexpr int ScaleForLevel(const int value, const int level) noexcept {
        return value * (9 + std::max(level, 1)) / 10;
    }

    // Renvoie attack avec ses dégâts adaptés à l'étage level
    constexpr Attack ScaledForLevel(Attack attack, const int level) noexcept {
        attack.damage = ScaleForLevel(attack.damage, level);
        return attack;
    }

    // Ennemi : un voyou du quartier
    class Enemy final : public Hostile {
    public:
        static constexpr int startHealth{75};
        static constexpr int fastPreferredDistance{1};    // Rapide : colle au joueur (couteau)
        static constexpr int heavyPreferredDistance{2};   // Costaud : reste plus loin (batte)

        // Crée un ennemi de type kind sur la case position ; PV et dégâts adaptés à l'étage level
        Enemy(const GridPos position, const EnemyKind kind, const int level = 1);

        // Renvoie le type de l'ennemi
        EnemyKind GetKind() const noexcept;

        // Renvoie "Voyou rapide" ou "Voyou costaud"
        std::string GetName() const override;

    private:
        EnemyKind kind;
    };

}
