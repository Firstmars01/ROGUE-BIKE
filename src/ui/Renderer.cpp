// Module ui.renderer (implémentation) : sprites en RAII et dessin avec raylib.
module;
#include <raylib.h>
import std;

module ui.renderer;

import core.attacks;
import core.game;

namespace ui {

    // Texture raylib en RAII : chargée à la construction, libérée à la destruction
    class TileSprite {
    public:
        // Charge file. Lève std::runtime_error (nom du fichier seulement) en cas d'échec.
        explicit TileSprite(const std::filesystem::path& file) : texture{LoadTexture(file.string().c_str())} {
            if (texture.id == 0) {
                throw std::runtime_error{std::format("Sprite introuvable : {}", file.filename().string())};
            }
        }

        // Libère la texture
        ~TileSprite() {
            UnloadTexture(texture);
        }

        TileSprite(const TileSprite&) = delete;
        TileSprite& operator=(const TileSprite&) = delete;

        // Dessine le sprite sur la case de centre center (bas du sprite aligné sur le bas du losange).
        // tint : teinte et transparence (blanc opaque par défaut)
        void DrawOnTile(const ScreenPos center, const Color tint = WHITE) const {
            const auto position = Vector2{
                center.x - halfTileWidth,
                center.y + halfTileHeight - static_cast<float>(texture.height)
            };
            DrawTextureV(texture, position, tint);
        }

        // Dessine le sprite debout, pieds posés sur ground ; flipped : retourné horizontalement
        // (les personnages regardent vers la droite par défaut) ; tint : teinte
        void DrawStanding(const ScreenPos ground, const bool flipped, const Color tint) const {
            const auto width = static_cast<float>(texture.width);
            const auto height = static_cast<float>(texture.height);
            DrawInto(Rectangle{ground.x - width / 2.0f, ground.y - height, width, height}, flipped, tint);
        }

        // Dessine le sprite centré sur center, agrandi scale fois ; flipped : retourné ; tint : teinte
        void DrawCentered(const ScreenPos center, const float scale, const bool flipped, const Color tint) const {
            const auto width = static_cast<float>(texture.width) * scale;
            const auto height = static_cast<float>(texture.height) * scale;
            DrawInto(Rectangle{center.x - width / 2.0f, center.y - height / 2.0f, width, height}, flipped, tint);
        }

        // Renvoie la hauteur du sprite en pixels
        float Height() const noexcept {
            return static_cast<float>(texture.height);
        }

    private:
        // Dessine toute l'image dans destination (retournée si flipped, teintée par tint)
        void DrawInto(const Rectangle destination, const bool flipped, const Color tint) const {
            const auto width = static_cast<float>(texture.width);
            // Largeur négative dans le rectangle source : raylib dessine l'image en miroir
            const auto source = Rectangle{0.0f, 0.0f, flipped ? -width : width, static_cast<float>(texture.height)};
            DrawTexturePro(texture, source, destination, Vector2{0.0f, 0.0f}, 0.0f, tint);
        }

        Texture2D texture;
    };

    namespace {
        // Fichiers des sprites d'effets, dans l'ordre de EffectSprite
        constexpr std::array<std::string_view, effectSpriteCount> effectFiles{
            "fx_impact.png", "fx_ring.png", "fx_shock.png", "fx_slash.png", "fx_smash.png", "fx_bottle.png",
            "fx_flame.png", "fx_spark.png", "fx_ember.png", "fx_dust.png", "fx_smoke.png", "fx_swoosh.png",
            "fx_parcel.png", "fx_chain.png", "fx_firecracker.png", "fx_blast.png", "fx_mudball.png", "fx_mud.png",
            "fx_glassbottle.png", "fx_glass.png", "fx_exhaust.png", "fx_can.png"
        };

        // Sprites des personnages jouables, dans l'ordre de core::CharacterKind
        constexpr std::array<std::string_view, core::allCharacters.size()> characterFiles{
            "player.png", "player_gang.png", "player_chopper.png", "player_motocross.png", "player_female.png",
            "player_delivery.png"
        };

        // Charge un sprite par fichier de files, depuis directory (dans l'ordre de files)
        template <std::size_t... Index>
        std::array<TileSprite, sizeof...(Index)> LoadSprites(const std::filesystem::path& directory,
                                                             const std::array<std::string_view, sizeof...(Index)>& files,
                                                             std::index_sequence<Index...>) {
            return {TileSprite{directory / files[Index]}...};
        }
    }

    // Toutes les textures du renderer
    struct Renderer::Sprites {
        TileSprite asphalt;
        TileSprite pavement;
        TileSprite sidewalk;
        TileSprite manhole;
        TileSprite metro;
        std::array<TileSprite, 3> buildings;   // Brique, béton, crépi
        std::array<TileSprite, core::allCharacters.size()> characters;   // Personnages jouables (ordre de CharacterKind)
        TileSprite fastEnemy;                   // Voyou en trottinette
        TileSprite heavyEnemy;                  // Voyou en rollers
        TileSprite civilian;                    // Joggeur
        TileSprite boss;                        // Cycliste
        std::array<TileSprite, effectSpriteCount> effects;   // Effets des attaques (ordre de EffectSprite)

        // Charge chaque sprite depuis directory
        explicit Sprites(const std::filesystem::path& directory)
            : asphalt{directory / "asphalt.png"},
              pavement{directory / "pavement.png"},
              sidewalk{directory / "sidewalk.png"},
              manhole{directory / "manhole.png"},
              metro{directory / "metro.png"},
              buildings{TileSprite{directory / "building_brick.png"},
                        TileSprite{directory / "building_concrete.png"},
                        TileSprite{directory / "building_stucco.png"}},
              characters{LoadSprites(directory, characterFiles, std::make_index_sequence<core::allCharacters.size()>{})},
              fastEnemy{directory / "enemy_fast.png"},
              heavyEnemy{directory / "enemy_heavy.png"},
              civilian{directory / "civilian.png"},
              boss{directory / "boss.png"},
              effects{LoadSprites(directory, effectFiles, std::make_index_sequence<effectSpriteCount>{})} {}

        // Renvoie le sprite du personnage kind
        const TileSprite& CharacterAt(const core::CharacterKind kind) const {
            return characters[static_cast<std::size_t>(kind)];
        }

        // Renvoie le sprite de l'effet sprite
        const TileSprite& EffectAt(const EffectSprite sprite) const {
            return effects[static_cast<std::size_t>(sprite)];
        }

        // Renvoie la variante d'immeuble de la case pos (toujours la même pour une case)
        const TileSprite& BuildingAt(const core::GridPos pos) const {
            return buildings[static_cast<std::size_t>((pos.x * 7 + pos.y * 13) % 3)];
        }
    };

    // Éléments internes à ce fichier
    namespace {

        // Barre de vie d'une entité : couleur et largeur
        struct HealthBarStyle {
            Color fill;
            float width;
        };

        constexpr HealthBarStyle playerBar{{70, 200, 90, 255}, 20.0f};
        constexpr HealthBarStyle enemyBar{{220, 50, 50, 255}, 20.0f};
        constexpr HealthBarStyle bossBar{{220, 50, 50, 255}, 40.0f};
        constexpr HealthBarStyle civilianBar{{90, 200, 230, 255}, 16.0f};

        // Le joueur immobilisé après une attaque est grisé
        constexpr Color lockedTint{120, 120, 130, 255};
        // Une entité qui vient d'être touchée clignote en rouge
        constexpr Color hitTint{255, 80, 80, 255};

        // Chiffres de dégâts : jaune sur un adversaire, rouge sur le joueur, ombre noire
        constexpr int damageFontSize{10};
        constexpr Color enemyDamageColor{255, 220, 60, 255};
        constexpr Color playerDamageColor{255, 70, 60, 255};
        constexpr Color civilianDamageColor{150, 220, 255, 255};

        // Renvoie la couleur du chiffre de dégâts selon l'entité touchée
        Color DamageColorFor(const core::HitTarget target) {
            switch (target) {
                case core::HitTarget::Player:
                    return playerDamageColor;
                case core::HitTarget::Civilian:
                    return civilianDamageColor;
                case core::HitTarget::Hostile:
                    break;
            }
            return enemyDamageColor;
        }
        // Décalage des pieds sous le centre de la case (le personnage paraît posé sur le sol)
        constexpr float footOffset{4.0f};

        constexpr Color healthBackgroundColor{30, 20, 20, 220};
        constexpr float healthBarHeight{3.0f};
        constexpr float healthBarGap{2.0f};       // Espace entre le sprite et la barre
        constexpr int countdownFontSize{10};
        constexpr float countdownGap{2.0f};       // Espace entre la barre de vie et le compteur

        // Surcouches des cases praticables (semi-transparentes)
        constexpr Color gridLineColor{255, 255, 255, 40};
        constexpr Color reachableColor{70, 150, 255, 90};
        constexpr Color hoveredReachableColor{150, 215, 255, 170};
        constexpr Color attackTargetColor{255, 160, 40, 80};
        constexpr Color dangerColor{220, 40, 40, 110};
        constexpr Color attackAreaColor{255, 70, 40, 190};
        constexpr Color hoveredColor{255, 255, 255, 60};

        // Surcouches présentes sur une case
        struct TileLayers {
            bool reachable;
            bool attackTarget;
            bool danger;
            bool attackArea;
            bool hovered;
        };

        // Un immeuble (32 px) recouvre 2 rangées de cases derrière lui
        constexpr int buildingRowsCovered{2};

        // Immeuble à moitié transparent quand il cache une entité ou la case visée
        constexpr Color seeThroughTint{255, 255, 255, 90};

        // Dessine un triangle plein quel que soit l'ordre des sommets
        // (raylib n'affiche que les triangles donnés dans le sens inverse des aiguilles d'une montre)
        void FillTriangle(const Vector2 a, const Vector2 b, const Vector2 c, const Color color) {
            const auto cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (cross < 0.0f) {
                DrawTriangle(a, b, c, color);
            } else if (cross > 0.0f) {
                DrawTriangle(a, c, b, color);
            }
        }

        // Renvoie la couleur de remplissage d'une case selon la surcouche la plus importante, ou std::nullopt
        std::optional<Color> OverlayColor(const TileLayers& layers) {
            if (layers.attackArea) {
                return attackAreaColor;
            }
            if (layers.danger) {
                return dangerColor;
            }
            if (layers.attackTarget) {
                return attackTargetColor;
            }
            if (layers.reachable) {
                return layers.hovered ? hoveredReachableColor : reachableColor;
            }
            if (layers.hovered) {
                return hoveredColor;
            }
            return std::nullopt;
        }

        // Dessine les surcouches d'une case praticable : quadrillage puis remplissage éventuel
        void DrawTileOverlays(const ScreenPos center, const TileLayers& layers) {
            const auto top = Vector2{center.x, center.y - halfTileHeight};
            const auto left = Vector2{center.x - halfTileWidth, center.y};
            const auto bottom = Vector2{center.x, center.y + halfTileHeight};
            const auto right = Vector2{center.x + halfTileWidth, center.y};
            DrawLineV(top, left, gridLineColor);
            DrawLineV(left, bottom, gridLineColor);
            DrawLineV(bottom, right, gridLineColor);
            DrawLineV(right, top, gridLineColor);
            if (const auto fill = OverlayColor(layers)) {
                FillTriangle(top, left, bottom, *fill);
                FillTriangle(top, bottom, right, *fill);
            }
        }

        // Dessine entity avec sprite posé sur ground (retourné si flipped, teinté par tint), sa barre de vie
        // au-dessus et, si countdown est fourni, le temps avant sa prochaine frappe au-dessus de la barre
        void DrawCharacter(const ScreenPos ground, const core::Entity& entity, const TileSprite& sprite,
                           const bool flipped, const Color tint, const HealthBarStyle& bar,
                           const std::optional<core::Seconds> countdown = std::nullopt) {
            const auto feet = ScreenPos{ground.x, ground.y + footOffset};
            sprite.DrawStanding(feet, flipped, tint);

            const auto ratio = static_cast<float>(entity.GetHealth()) / static_cast<float>(entity.GetMaxHealth());
            const auto left = feet.x - bar.width / 2.0f;
            const auto top = feet.y - sprite.Height() - healthBarGap - healthBarHeight;
            DrawRectangleRec(Rectangle{left - 1.0f, top - 1.0f, bar.width + 2.0f, healthBarHeight + 2.0f},
                             healthBackgroundColor);
            DrawRectangleRec(Rectangle{left, top, bar.width * ratio, healthBarHeight}, bar.fill);

            if (countdown) {
                const auto text = std::format("{:.1f}", countdown->count());
                const auto textWidth = static_cast<float>(MeasureText(text.c_str(), countdownFontSize));
                DrawText(text.c_str(), static_cast<int>(feet.x - textWidth / 2.0f),
                         static_cast<int>(top - countdownGap - static_cast<float>(countdownFontSize)), countdownFontSize,
                         RAYWHITE);
            }
        }

        // Renvoie le compteur à afficher au-dessus d'un adversaire (seulement s'il est actif)
        std::optional<core::Seconds> CountdownOf(const core::Hostile& hostile) {
            return hostile.IsActive() ? std::optional{hostile.TimeBeforeStrike()} : std::nullopt;
        }

        // Renvoie la teinte d'une entité en position : rouge si elle clignote, sinon normal
        Color TintAt(const Effects& effects, const core::GridPos position, const Color normal) {
            return effects.IsFlashing(position) ? hitTint : normal;
        }

        // Renvoie color avec l'opacité opacity (0 à 1)
        Color WithOpacity(const Color color, const float opacity) {
            return Color{color.r, color.g, color.b,
                         static_cast<unsigned char>(std::clamp(opacity, 0.0f, 1.0f) * static_cast<float>(color.a))};
        }

        // Dessine text centré horizontalement sur center, avec une ombre noire d'un pixel
        void DrawShadowedText(const std::string& text, const ScreenPos center, const int fontSize, const Color color) {
            const auto x = static_cast<int>(center.x - static_cast<float>(MeasureText(text.c_str(), fontSize)) / 2.0f);
            const auto y = static_cast<int>(center.y);
            DrawText(text.c_str(), x + 1, y + 1, fontSize, WithOpacity(BLACK, static_cast<float>(color.a) / 255.0f));
            DrawText(text.c_str(), x, y, fontSize, color);
        }

        // Indique si un immeuble en building recouvre à l'écran la case target : cases (x - i, y - j)
        // derrière lui avec |i - j| <= 1 et i, j <= buildingRowsCovered
        bool Covers(const core::GridPos building, const core::GridPos target) {
            const auto i = building.x - target.x;
            const auto j = building.y - target.y;
            return i >= 0 && j >= 0 && i <= buildingRowsCovered && j <= buildingRowsCovered
                   && i + j > 0 && std::abs(i - j) <= 1;
        }

        // Indique si un immeuble en building recouvre une case qui vérifie matches
        template <typename Predicate>
        bool CoversAny(const core::GridPos building, const Predicate& matches) {
            for (auto i = 0; i <= buildingRowsCovered; ++i) {
                for (auto j = 0; j <= buildingRowsCovered; ++j) {
                    const auto behind = core::GridPos{building.x - i, building.y - j};
                    if (Covers(building, behind) && matches(behind)) {
                        return true;
                    }
                }
            }
            return false;
        }

        // Entité dessinée sur une case
        enum class OccupantKind {
            Player,
            Enemy,      // index dans SceneView::enemies
            Civilian,   // index dans SceneView::civilians
            Boss        // posé sur sa dernière case (dessiné après ses 4 cases)
        };

        // Occupant d'une case : type et index dans la liste correspondante
        struct Occupant {
            OccupantKind kind;
            std::size_t index;
        };

        // Tables d'une image, une valeur par case : surcouches, cases à ne pas cacher, rues, occupants.
        // Construites une seule fois par image : le dessin ne reparcourt plus les listes pour chaque case.
        class SceneIndex {
        public:
            // Remplit les tables à partir de scene
            // (parenthèses : constructeur « taille, valeur » des vecteurs, et non une liste d'éléments)
            explicit SceneIndex(const SceneView& scene)
                : width{scene.dungeon.grid.GetWidth()},
                  height{scene.dungeon.grid.GetHeight()},
                  layers(Size()),
                  important(Size(), false),
                  corridor(Size(), false),
                  occupants(Size()) {
                MarkLayers(scene);
                MarkCorridors(scene.dungeon);
                MarkOccupants(scene);
            }

            // Renvoie les surcouches de pos (case de la carte)
            const TileLayers& LayersAt(const core::GridPos pos) const {
                return layers[*IndexOf(pos)];
            }

            // Indique si pos ne doit pas être cachée par un immeuble (entité ou case survolée)
            bool IsImportant(const core::GridPos pos) const {
                const auto index = IndexOf(pos);
                return index && important[*index];
            }

            // Indique si pos est une rue (case praticable hors de toute salle)
            bool IsCorridor(const core::GridPos pos) const {
                const auto index = IndexOf(pos);
                return index && corridor[*index];
            }

            // Renvoie l'entité à dessiner sur pos, ou std::nullopt
            std::optional<Occupant> OccupantAt(const core::GridPos pos) const {
                return occupants[*IndexOf(pos)];
            }

        private:
            // Renvoie le nombre de cases
            std::size_t Size() const {
                return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            }

            // Renvoie l'index de pos dans les tables, ou std::nullopt hors de la carte
            std::optional<std::size_t> IndexOf(const core::GridPos pos) const {
                if (pos.x < 0 || pos.y < 0 || pos.x >= width || pos.y >= height) {
                    return std::nullopt;
                }
                return static_cast<std::size_t>(pos.y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(pos.x);
            }

            // Active la surcouche member sur chaque case de tiles
            void Mark(const std::vector<core::GridPos>& tiles, bool TileLayers::* const member) {
                for (const auto& tile : tiles) {
                    if (const auto index = IndexOf(tile)) {
                        layers[*index].*member = true;
                    }
                }
            }

            // Surcouches de la scène et case survolée
            void MarkLayers(const SceneView& scene) {
                Mark(scene.reachableTiles, &TileLayers::reachable);
                Mark(scene.attackTargets, &TileLayers::attackTarget);
                Mark(scene.dangerTiles, &TileLayers::danger);
                Mark(scene.attackArea, &TileLayers::attackArea);
                if (scene.hoveredTile) {
                    Mark({*scene.hoveredTile}, &TileLayers::hovered);
                    MarkImportant(*scene.hoveredTile);
                }
            }

            // Rues : cases praticables qui ne sont dans aucune salle
            void MarkCorridors(const core::Dungeon& dungeon) {
                auto inRoom = std::vector<bool>(Size(), false);
                for (const auto& room : dungeon.rooms) {
                    for (auto y = room.GetY(); y < room.GetY() + room.GetHeight(); ++y) {
                        for (auto x = room.GetX(); x < room.GetX() + room.GetWidth(); ++x) {
                            if (const auto index = IndexOf(core::GridPos{x, y})) {
                                inRoom[*index] = true;
                            }
                        }
                    }
                }
                for (auto y = 0; y < height; ++y) {
                    for (auto x = 0; x < width; ++x) {
                        const auto index = *IndexOf(core::GridPos{x, y});
                        corridor[index] = !inRoom[index] && dungeon.grid.IsWalkable(core::GridPos{x, y});
                    }
                }
            }

            // Entités : case où les dessiner, et cases qu'aucun immeuble ne doit cacher
            void MarkOccupants(const SceneView& scene) {
                Place(scene.player.GetPosition(), Occupant{OccupantKind::Player, 0});
                for (auto index = std::size_t{0}; index < scene.enemies.size(); ++index) {
                    Place(scene.enemies[index]->GetPosition(), Occupant{OccupantKind::Enemy, index});
                }
                for (auto index = std::size_t{0}; index < scene.civilians.size(); ++index) {
                    Place(scene.civilians[index].GetPosition(), Occupant{OccupantKind::Civilian, index});
                }
                if (scene.boss) {
                    const auto tiles = scene.boss->OccupiedTiles();
                    std::ranges::for_each(tiles, [this](const core::GridPos tile) { MarkImportant(tile); });
                    Place(tiles.back(), Occupant{OccupantKind::Boss, 0});
                }
            }

            // Pose occupant sur pos (case importante)
            void Place(const core::GridPos pos, const Occupant occupant) {
                if (const auto index = IndexOf(pos)) {
                    occupants[*index] = occupant;
                    important[*index] = true;
                }
            }

            // Marque pos comme case qu'aucun immeuble ne doit cacher
            void MarkImportant(const core::GridPos pos) {
                if (const auto index = IndexOf(pos)) {
                    important[*index] = true;
                }
            }

            int width;
            int height;
            std::vector<TileLayers> layers;
            std::vector<bool> important;
            std::vector<bool> corridor;
            std::vector<std::optional<Occupant>> occupants;
        };

        // Dessine occupant sur la case de centre center avec les textures sprites ; origin : centre de la case (0, 0) ;
        // playerScreenX : abscisse du joueur (les autres entités se tournent vers lui)
        void DrawOccupant(const SceneView& scene, const Occupant& occupant, const ScreenPos center, const float playerScreenX,
                          const Renderer::Sprites& sprites, const ScreenPos origin) {
            // Orientation : le joueur regarde vers la case visée, les autres vers le joueur
            const auto facesPlayer = playerScreenX < center.x;
            switch (occupant.kind) {
                case OccupantKind::Player: {
                    const auto& player = scene.player;
                    const auto facesLeft = scene.hoveredTile && GridToScreen(*scene.hoveredTile, origin).x < center.x;
                    DrawCharacter(center, player, sprites.CharacterAt(scene.character), facesLeft,
                                  TintAt(scene.effects, player.GetPosition(), player.IsLocked() ? lockedTint : WHITE), playerBar);
                    break;
                }
                case OccupantKind::Enemy: {
                    const auto& enemy = *scene.enemies[occupant.index];
                    const auto& sprite = enemy.GetKind() == core::EnemyKind::Fast ? sprites.fastEnemy : sprites.heavyEnemy;
                    DrawCharacter(center, enemy, sprite, facesPlayer, TintAt(scene.effects, enemy.GetPosition(), WHITE),
                                  enemyBar, CountdownOf(enemy));
                    break;
                }
                case OccupantKind::Civilian: {
                    const auto& civilian = scene.civilians[occupant.index];
                    DrawCharacter(center, civilian, sprites.civilian, facesPlayer,
                                  TintAt(scene.effects, civilian.GetPosition(), WHITE), civilianBar);
                    break;
                }
                case OccupantKind::Boss: {
                    // Centré sur son carré : milieu de sa première et de sa dernière case (center)
                    const auto& boss = *scene.boss;
                    const auto first = GridToScreen(boss.GetPosition(), origin);
                    const auto middle = ScreenPos{(first.x + center.x) / 2.0f, (first.y + center.y) / 2.0f};
                    DrawCharacter(middle, boss, sprites.boss, playerScreenX < middle.x,
                                  TintAt(scene.effects, boss.GetPosition(), WHITE), bossBar, CountdownOf(boss));
                    break;
                }
            }
        }

    }

    Renderer::Renderer(const int mapWidth, const int mapHeight, const int screenWidth, const int screenHeight,
                       const std::filesystem::path& spritesDirectory)
        : origin{CenteredOrigin(mapWidth, mapHeight, screenWidth, screenHeight)},
          screenCenter{static_cast<float>(screenWidth) / 2.0f, static_cast<float>(screenHeight) / 2.0f},
          sprites{std::make_unique<Sprites>(spritesDirectory)} {}

    // Défini ici : Sprites n'est complet que dans ce fichier
    Renderer::~Renderer() = default;

    void Renderer::DrawCharacterPreview(const core::CharacterKind kind, const ScreenPos center, const float scale) const {
        sprites->CharacterAt(kind).DrawCentered(center, scale, false, WHITE);
    }

    void Renderer::ZoomIn() noexcept {
        zoom = std::min(zoom + 1, maxZoom);
    }

    void Renderer::ZoomOut() noexcept {
        zoom = std::max(zoom - 1, minZoom);
    }

    int Renderer::GetZoom() const noexcept {
        return zoom;
    }

    ScreenPos Renderer::GetOrigin() const noexcept {
        return origin;
    }

    core::GridPos Renderer::CellAt(const ScreenPos screen, const core::GridPos focus) const noexcept {
        return ScreenToGrid(ScreenToWorld(screen, View(focus)), origin);
    }

    CameraView Renderer::View(const core::GridPos focus) const noexcept {
        if (zoom == minZoom) {
            // Vue fixe : le monde est affiché tel quel
            return CameraView{screenCenter, screenCenter, 1.0f};
        }
        return CameraView{GridToScreen(focus, origin), screenCenter, static_cast<float>(zoom)};
    }

    void Renderer::DrawScene(const SceneView& scene) const {
        // Tout le monde est dessiné à travers la caméra
        const auto view = View(scene.player.GetPosition());
        BeginMode2D(Camera2D{Vector2{view.offset.x, view.offset.y}, Vector2{view.target.x, view.target.y}, 0.0f, view.zoom});
        DrawWorld(scene);
        DrawEffects(scene.effects);
        EndMode2D();
    }

    void Renderer::DrawWorld(const SceneView& scene) const {
        const auto& dungeon = scene.dungeon;
        const auto& grid = dungeon.grid;
        const auto index = SceneIndex{scene};
        const auto playerScreenX = GridToScreen(scene.player.GetPosition(), origin).x;

        // Parcours par diagonales (sum = x + y), en gardant y = sum - x dans la grille
        for (auto sum = 0; sum <= grid.GetWidth() + grid.GetHeight() - 2; ++sum) {
            const auto firstX = std::max(0, sum - (grid.GetHeight() - 1));
            const auto lastX = std::min(sum, grid.GetWidth() - 1);
            for (auto x = firstX; x <= lastX; ++x) {
                const auto pos = core::GridPos{x, sum - x};
                const auto center = GridToScreen(pos, origin);
                const auto tile = grid.GetTile(pos).value_or(core::TileType::Empty);
                switch (tile) {
                    case core::TileType::Floor:
                        if (pos == dungeon.playerStart) {
                            sprites->manhole.DrawOnTile(center);
                        } else {
                            (index.IsCorridor(pos) ? sprites->asphalt : sprites->pavement).DrawOnTile(center);
                        }
                        break;
                    case core::TileType::Stairs:
                        sprites->metro.DrawOnTile(center);
                        break;
                    case core::TileType::Wall:
                        if (CoversAny(pos, [&index](const core::GridPos behind) { return index.IsCorridor(behind); })) {
                            // Trottoir bas devant une rue pour la laisser voir
                            sprites->sidewalk.DrawOnTile(center);
                        } else {
                            // Immeuble, transparent s'il cache une entité ou la case visée
                            const auto hides = CoversAny(pos, [&index](const core::GridPos behind) { return index.IsImportant(behind); });
                            sprites->BuildingAt(pos).DrawOnTile(center, hides ? seeThroughTint : WHITE);
                        }
                        break;
                    case core::TileType::Empty:
                        break;
                }

                // Surcouches et entités juste après leur case : les immeubles placés devant les recouvrent
                if (tile == core::TileType::Floor || tile == core::TileType::Stairs) {
                    DrawTileOverlays(center, index.LayersAt(pos));
                }
                if (const auto occupant = index.OccupantAt(pos)) {
                    DrawOccupant(scene, *occupant, center, playerScreenX, *sprites, origin);
                }
            }
        }
    }

    void Renderer::DrawEffects(const Effects& effects) const {
        // Particules apparues (dans l'ordre de création), puis chiffres de dégâts par-dessus
        for (const auto& particle : effects.GetParticles()) {
            if (HasStarted(particle.time)) {
                sprites->EffectAt(particle.sprite).DrawCentered(PositionOf(particle), ScaleOf(particle), IsFlipped(particle),
                                                               WithOpacity(WHITE, OpacityOf(particle)));
            }
        }
        for (const auto& text : effects.GetDamageTexts()) {
            if (HasStarted(text.time)) {
                const auto color = DamageColorFor(text.target);
                DrawShadowedText(std::format("-{}", text.amount), ScreenPos{text.start.x, text.start.y - RiseOf(text)},
                                 damageFontSize, WithOpacity(color, 1.0f - Progress(text.time)));
            }
        }
    }

}
