// Module ui.scene (interface) : ce qu'il faut dessiner pour une image (SceneView) et ses tables par case
// (cases cachées par le brouillard, surcouches, rues, entités, cases qu'un immeuble ne doit pas cacher). Logique pure, sans raylib :
// le dessin est fait par ui.renderer. Implémentation : Scene.cpp
module;
import std;

export module ui.scene;

import core.grid;
import core.dungeonGenerator;
import core.entities;
import core.bosses;
import core.characters;
import core.fog;
import ui.effects;
import ui.animation;

export namespace ui {

    // Ce qu'il faut dessiner pour une image (références vers les données de l'application)
    struct SceneView {
        const core::Dungeon& dungeon;
        const core::FogOfWar& fog;                          // Brouillard de guerre (cases jamais vues)
        const core::Player& player;
        core::CharacterKind character;                      // Personnage du joueur (choisit son sprite)
        const std::vector<std::unique_ptr<core::Enemy>>& enemies;
        const std::vector<core::Civilian>& civilians;
        const std::unique_ptr<core::Boss>& boss;            // Vide si le boss est mort
        const std::vector<core::GridPos>& reachableTiles;   // Zone de déplacement du joueur (bleu)
        const std::vector<core::GridPos>& attackTargets;    // Cases visables avec l'attaque choisie (orange)
        const std::vector<core::GridPos>& attackArea;       // Zone touchée par l'attaque visée (rouge vif)
        const std::vector<core::GridPos>& dangerTiles;      // Frappes imminentes des adversaires (rouge)
        std::optional<core::GridPos> hoveredTile;           // Case praticable sous la souris
        const Effects& effects;                             // Effets des attaques en cours
        const Animator& animator;                           // Positions affichées des entités (mouvements)
        const RevealFade& reveal;                           // Fondus des cases tout juste révélées
    };

    // Un immeuble (32 px) recouvre 2 rangées de cases derrière lui
    inline constexpr int buildingRowsCovered{2};

    // Indique si un immeuble en building recouvre à l'écran la case target : cases (x - i, y - j)
    // derrière lui avec |i - j| <= 1 et i, j <= buildingRowsCovered
    constexpr bool Covers(const core::GridPos building, const core::GridPos target) noexcept {
        const auto i = building.x - target.x;
        const auto j = building.y - target.y;
        const auto gap = i > j ? i - j : j - i;
        return i >= 0 && j >= 0 && i <= buildingRowsCovered && j <= buildingRowsCovered && i + j > 0 && gap <= 1;
    }

    // Surcouches présentes sur une case
    struct TileLayers {
        bool reachable{false};
        bool attackTarget{false};
        bool danger{false};
        bool attackArea{false};
        bool hovered{false};
    };

    // Entité dessinée sur une case
    enum class OccupantKind {
        Player,
        Enemy,      // index dans SceneView::enemies
        Civilian,   // index dans SceneView::civilians
        Boss        // posé sur sa dernière case (dessiné après ses 4 cases)
    };

    // Occupant d'une case : type et index dans la liste correspondante
    struct Occupant {
        OccupantKind kind{OccupantKind::Player};
        std::size_t index{0};
    };

    // Tables d'une image, une valeur par case : cases cachées, surcouches, cases à ne pas cacher, rues, occupants.
    // Sur une case cachée par le brouillard : aucune entité, aucune surcouche sauf les frappes imminentes (rouge).
    // Construites une seule fois par image : le dessin ne reparcourt plus les listes pour chaque case.
    class SceneIndex {
    public:
        // Remplit les tables à partir de scene
        explicit SceneIndex(const SceneView& scene);

        // Renvoie les surcouches de pos (précondition : pos dans la carte)
        const TileLayers& LayersAt(const core::GridPos pos) const;

        // Indique si pos ne doit pas être cachée par un immeuble (entité ou case survolée)
        bool IsImportant(const core::GridPos pos) const;

        // Indique si pos est une rue (case praticable hors de toute salle)
        bool IsCorridor(const core::GridPos pos) const;

        // Indique si pos est cachée par le brouillard (jamais vue ; false hors de la carte)
        bool IsHidden(const core::GridPos pos) const;

        // Renvoie l'avancement du fondu de pos : 0 (tout juste révélée, encore sombre) à 1 (couleur normale ;
        // aussi hors de la carte et pour une case révélée depuis longtemps)
        float RevealAt(const core::GridPos pos) const;

        // Renvoie l'entité à dessiner sur pos, ou std::nullopt (précondition : pos dans la carte)
        std::optional<Occupant> OccupantAt(const core::GridPos pos) const;

        // Indique si un immeuble en building recouvre une rue déjà vue (il est alors dessiné en trottoir bas ;
        // une rue cachée ne trahit pas son tracé)
        bool HidesCorridor(const core::GridPos building) const;

        // Indique si un immeuble en building recouvre une case importante (il est alors transparent)
        bool HidesImportant(const core::GridPos building) const;

    private:
        // Renvoie le nombre de cases
        std::size_t Size() const noexcept;

        // Renvoie l'index de pos dans les tables, ou std::nullopt hors de la carte
        std::optional<std::size_t> IndexOf(const core::GridPos pos) const noexcept;

        // Renvoie l'index de pos dans les tables (précondition, vérifiée par assert : pos dans la carte)
        std::size_t IndexInside(const core::GridPos pos) const;

        // Indique si pos est une rue déjà vue
        bool IsRevealedCorridor(const core::GridPos pos) const;

        // Indique si building recouvre une case pour laquelle test renvoie true
        bool CoversAny(const core::GridPos building, bool (SceneIndex::* const test)(core::GridPos) const) const;

        // Active la surcouche member sur chaque case de tiles (sur les cases cachées seulement si evenInFog)
        void Mark(const std::vector<core::GridPos>& tiles, bool TileLayers::* const member, const bool evenInFog);

        // Cases cachées : celles que fog n'a pas encore révélées
        void MarkHidden(const core::FogOfWar& fog);

        // Avancement du fondu des cases en train d'apparaître
        void MarkReveal(const RevealFade& fade);

        // Surcouches de la scène et case survolée
        void MarkLayers(const SceneView& scene);

        // Rues : cases praticables qui ne sont dans aucune salle
        void MarkCorridors(const core::Dungeon& dungeon);

        // Entités visibles (hors des cases cachées) : case où les dessiner, et cases qu'aucun immeuble ne doit cacher
        void MarkOccupants(const SceneView& scene);

        // Pose occupant sur pos (case importante)
        void Place(const core::GridPos pos, const Occupant occupant);

        // Pose occupant sur pos seulement si pos n'est pas cachée par le brouillard
        void PlaceIfVisible(const core::GridPos pos, const Occupant occupant);

        // Marque pos comme case qu'aucun immeuble ne doit cacher
        void MarkImportant(const core::GridPos pos);

        int width{};
        int height{};
        std::vector<TileLayers> layers{};
        std::vector<bool> important{};
        std::vector<bool> corridor{};
        std::vector<bool> hidden{};
        std::vector<float> reveal{};
        std::vector<std::optional<Occupant>> occupants{};
    };

}
