// Module ui.renderer (implémentation) : sprites en RAII et dessin avec raylib.
module;
#include <cassert>
#include <raylib.h>
import std;

module ui.renderer;

import core.attacks;
import core.dungeonGenerator;
import core.entities;
import core.bosses;
import core.game;
import ui.animation;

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
        // (les personnages regardent vers la droite par défaut) ; tint : teinte ; pose : soulevé, étiré et
        // incliné autour des pieds
        void DrawStanding(const ScreenPos ground, const bool flipped, const Color tint, const Pose& pose) const {
            const auto width = static_cast<float>(texture.width) * (2.0f - pose.stretch);
            const auto height = static_cast<float>(texture.height) * pose.stretch;
            // Le point d'ancrage (milieu du bas du sprite) est placé sur les pieds : la rotation se fait autour
            DrawInto(Rectangle{ground.x, ground.y - pose.lift, width, height}, Vector2{width / 2.0f, height}, pose.tilt,
                     flipped, tint);
        }

        // Dessine le sprite centré sur center, agrandi scale fois ; flipped : retourné ; tint : teinte
        void DrawCentered(const ScreenPos center, const float scale, const bool flipped, const Color tint) const {
            const auto width = static_cast<float>(texture.width) * scale;
            const auto height = static_cast<float>(texture.height) * scale;
            DrawInto(Rectangle{center.x - width / 2.0f, center.y - height / 2.0f, width, height}, Vector2{0.0f, 0.0f},
                     0.0f, flipped, tint);
        }

        // Renvoie la hauteur du sprite en pixels
        float Height() const noexcept {
            return static_cast<float>(texture.height);
        }

    private:
        // Dessine toute l'image dans destination, ancrée en anchor (relatif à destination) et tournée de rotation
        // degrés autour de ce point (retournée si flipped, teintée par tint)
        void DrawInto(const Rectangle destination, const Vector2 anchor, const float rotation, const bool flipped,
                      const Color tint) const {
            const auto width = static_cast<float>(texture.width);
            // Largeur négative dans le rectangle source : raylib dessine l'image en miroir
            const auto source = Rectangle{0.0f, 0.0f, flipped ? -width : width, static_cast<float>(texture.height)};
            DrawTexturePro(texture, source, destination, anchor, rotation, tint);
        }

        Texture2D texture;
    };

    namespace {
        // Fichiers des sprites d'effets, dans l'ordre de EffectSprite
        constexpr std::array<std::string_view, effectSpriteCount> effectFiles{
            "fx_impact.png", "fx_ring.png", "fx_shock.png", "fx_slash.png", "fx_smash.png", "fx_bottle.png",
            "fx_flame.png", "fx_spark.png", "fx_ember.png", "fx_dust.png", "fx_smoke.png", "fx_swoosh.png",
            "fx_parcel.png", "fx_chain.png", "fx_firecracker.png", "fx_blast.png", "fx_mudball.png", "fx_mud.png",
            "fx_glassbottle.png", "fx_glass.png", "fx_exhaust.png", "fx_can.png", "fx_muzzle.png", "fx_bullet.png",
            "fx_cane.png", "fx_heal.png", "fx_stars.png"
        };

        // Sprites des boss, dans l'ordre de core::BossKind
        constexpr std::array<std::string_view, core::allBosses.size()> bossFiles{
            "boss.png", "boss_police.png", "boss_granny.png", "boss_car.png"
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
        std::array<TileSprite, core::allBosses.size()> bosses;   // Boss (ordre de BossKind)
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
              bosses{LoadSprites(directory, bossFiles, std::make_index_sequence<core::allBosses.size()>{})},
              effects{LoadSprites(directory, effectFiles, std::make_index_sequence<effectSpriteCount>{})} {}

        // Renvoie le sprite du personnage kind (contrat : kind est une valeur de CharacterKind)
        const TileSprite& CharacterAt(const core::CharacterKind kind) const {
            const auto index = static_cast<std::size_t>(kind);
            assert(index < characters.size());
            return characters[index];
        }

        // Renvoie le sprite du boss kind (contrat : kind est une valeur de BossKind)
        const TileSprite& BossAt(const core::BossKind kind) const {
            const auto index = static_cast<std::size_t>(kind);
            assert(index < bosses.size());
            return bosses[index];
        }

        // Renvoie le sprite de l'effet sprite (contrat : sprite est une valeur de EffectSprite)
        const TileSprite& EffectAt(const EffectSprite sprite) const {
            const auto index = static_cast<std::size_t>(sprite);
            assert(index < effects.size());
            return effects[index];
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

        // Textes flottants, avec une ombre noire : jaune sur un adversaire, rouge sur le joueur, bleu clair sur un civil,
        // orange pour la brûlure, vert pour les PV rendus, doré et plus grand pour un nouveau rang
        constexpr int damageFontSize{10};
        constexpr int rankUpFontSize{14};
        constexpr Color enemyDamageColor{255, 220, 60, 255};
        constexpr Color playerDamageColor{255, 70, 60, 255};
        constexpr Color civilianDamageColor{150, 220, 255, 255};
        constexpr Color burnDamageColor{255, 140, 30, 255};
        constexpr Color healColor{90, 230, 110, 255};
        constexpr Color rankUpColor{255, 205, 50, 255};

        // Renvoie la couleur d'un texte flottant selon sa nature
        Color TextColorFor(const TextKind kind) {
            switch (kind) {
                case TextKind::PlayerDamage:
                    return playerDamageColor;
                case TextKind::CivilianDamage:
                    return civilianDamageColor;
                case TextKind::BurnDamage:
                    return burnDamageColor;
                case TextKind::Heal:
                    return healColor;
                case TextKind::RankUp:
                    return rankUpColor;
                case TextKind::HostileDamage:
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
        constexpr float starsGap{22.0f};          // Hauteur des étoiles (voiture étourdie) au-dessus du sprite

        // Surcouches des cases praticables (semi-transparentes)
        constexpr Color gridLineColor{255, 255, 255, 40};
        constexpr Color reachableColor{70, 150, 255, 90};
        constexpr Color hoveredReachableColor{150, 215, 255, 170};
        constexpr Color attackTargetColor{255, 160, 40, 80};
        constexpr Color dangerColor{220, 40, 40, 110};
        constexpr Color attackAreaColor{255, 70, 40, 190};
        constexpr Color hoveredColor{255, 255, 255, 60};

        // Immeuble à moitié transparent quand il cache une entité ou la case visée
        constexpr Color seeThroughTint{255, 255, 255, 90};

        // Brouillard de guerre : silhouette très sombre (on devine le sol et les immeubles)
        constexpr Color fogTint{38, 40, 58, 255};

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

        // Dessine les surcouches d'une case praticable : quadrillage (sauf dans le brouillard, hidden) puis
        // remplissage éventuel
        void DrawTileOverlays(const ScreenPos center, const TileLayers& layers, const bool hidden) {
            const auto top = Vector2{center.x, center.y - halfTileHeight};
            const auto left = Vector2{center.x - halfTileWidth, center.y};
            const auto bottom = Vector2{center.x, center.y + halfTileHeight};
            const auto right = Vector2{center.x + halfTileWidth, center.y};
            if (!hidden) {
                DrawLineV(top, left, gridLineColor);
                DrawLineV(left, bottom, gridLineColor);
                DrawLineV(bottom, right, gridLineColor);
                DrawLineV(right, top, gridLineColor);
            }
            if (const auto fill = OverlayColor(layers)) {
                FillTriangle(top, left, bottom, *fill);
                FillTriangle(top, bottom, right, *fill);
            }
        }

        // Renvoie color avec l'opacité opacity (0 à 1)
        Color WithOpacity(const Color color, const float opacity) {
            return Color{color.r, color.g, color.b,
                         static_cast<unsigned char>(std::clamp(opacity, 0.0f, 1.0f) * static_cast<float>(color.a))};
        }

        // Renvoie la couleur entre from (t = 0) et to (t = 1), composante par composante
        Color Blend(const Color from, const Color to, const float t) {
            const auto part = std::clamp(t, 0.0f, 1.0f);
            const auto mix = [part](const unsigned char a, const unsigned char b) {
                return static_cast<unsigned char>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * part);
            };
            return Color{mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(from.a, to.a)};
        }

        // Dessine entity avec sprite posé sur ground (retourné si flipped, teinté par tint), sa barre de vie
        // au-dessus et, si countdown est fourni, le temps avant sa prochaine frappe au-dessus de la barre.
        // L'opacité de tint s'applique aussi à la barre et au compteur (fondu d'une entité qui apparaît).
        void DrawCharacter(const Animator& animator, const ScreenPos ground, const core::Entity& entity,
                           const TileSprite& sprite, const bool flipped, const Color tint, const HealthBarStyle& bar,
                           const std::optional<core::Seconds> countdown = std::nullopt) {
            const auto feet = ScreenPos{ground.x, ground.y + footOffset};
            // Posture animée (repos ou mouvement) ; la barre de vie reste fixe au-dessus des pieds
            sprite.DrawStanding(feet, flipped, tint, animator.PoseOf(entity.GetId()));
            const auto opacity = static_cast<float>(tint.a) / 255.0f;

            const auto ratio = static_cast<float>(entity.GetHealth()) / static_cast<float>(entity.GetMaxHealth());
            const auto left = feet.x - bar.width / 2.0f;
            const auto top = feet.y - sprite.Height() - healthBarGap - healthBarHeight;
            DrawRectangleRec(Rectangle{left - 1.0f, top - 1.0f, bar.width + 2.0f, healthBarHeight + 2.0f},
                             WithOpacity(healthBackgroundColor, opacity));
            DrawRectangleRec(Rectangle{left, top, bar.width * ratio, healthBarHeight}, WithOpacity(bar.fill, opacity));

            if (countdown) {
                const auto text = std::format("{:.1f}", countdown->count());
                const auto textWidth = static_cast<float>(MeasureText(text.c_str(), countdownFontSize));
                DrawText(text.c_str(), static_cast<int>(feet.x - textWidth / 2.0f),
                         static_cast<int>(top - countdownGap - static_cast<float>(countdownFontSize)), countdownFontSize,
                         WithOpacity(RAYWHITE, opacity));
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

        // Dessine text centré horizontalement sur center, avec une ombre noire d'un pixel
        void DrawShadowedText(const std::string& text, const ScreenPos center, const int fontSize, const Color color) {
            const auto x = static_cast<int>(center.x - static_cast<float>(MeasureText(text.c_str(), fontSize)) / 2.0f);
            const auto y = static_cast<int>(center.y);
            DrawText(text.c_str(), x + 1, y + 1, fontSize, WithOpacity(BLACK, static_cast<float>(color.a) / 255.0f));
            DrawText(text.c_str(), x, y, fontSize, color);
        }

        // Renvoie la position affichée de entity (en mouvement) ; logical : centre de sa case réelle
        ScreenPos ShownAt(const SceneView& scene, const core::Entity& entity, const ScreenPos logical) {
            return scene.animator.PositionOf(entity.GetId(), logical);
        }

        // Dessine occupant, dont la case réelle a pour centre center, à sa position affichée, avec les textures sprites ;
        // origin : centre de la case (0, 0) ; playerScreenX : abscisse affichée du joueur (les autres se tournent vers lui) ;
        // opacity : fondu de sa case tout juste révélée (1 : opaque)
        void DrawOccupant(const SceneView& scene, const Occupant& occupant, const ScreenPos center, const float playerScreenX,
                          const Renderer::Sprites& sprites, const ScreenPos origin, const float opacity) {
            // Orientation : le joueur regarde vers la case visée, les autres vers le joueur
            switch (occupant.kind) {
                case OccupantKind::Player: {
                    const auto& player = scene.player;
                    const auto shown = ShownAt(scene, player, center);
                    const auto facesLeft = scene.hoveredTile && GridToScreen(*scene.hoveredTile, origin).x < shown.x;
                    DrawCharacter(scene.animator, shown, player, sprites.CharacterAt(scene.character), facesLeft,
                                  WithOpacity(TintAt(scene.effects, player.GetPosition(), player.IsLocked() ? lockedTint : WHITE),
                                              opacity),
                                  playerBar);
                    break;
                }
                case OccupantKind::Enemy: {
                    const auto& enemy = *scene.enemies[occupant.index];
                    const auto shown = ShownAt(scene, enemy, center);
                    const auto& sprite = enemy.GetKind() == core::EnemyKind::Fast ? sprites.fastEnemy : sprites.heavyEnemy;
                    DrawCharacter(scene.animator, shown, enemy, sprite, playerScreenX < shown.x,
                                  WithOpacity(TintAt(scene.effects, enemy.GetPosition(), WHITE), opacity), enemyBar,
                                  CountdownOf(enemy));
                    break;
                }
                case OccupantKind::Civilian: {
                    const auto& civilian = scene.civilians[occupant.index];
                    const auto shown = ShownAt(scene, civilian, center);
                    DrawCharacter(scene.animator, shown, civilian, sprites.civilian, playerScreenX < shown.x,
                                  WithOpacity(TintAt(scene.effects, civilian.GetPosition(), WHITE), opacity), civilianBar);
                    break;
                }
                case OccupantKind::Boss: {
                    // Centré sur son carré : milieu de sa première et de sa dernière case (center), décalé du mouvement
                    // de sa première case
                    const auto& boss = *scene.boss;
                    const auto logicalFirst = GridToScreen(boss.GetPosition(), origin);
                    const auto first = ShownAt(scene, boss, logicalFirst);
                    const auto last = ScreenPos{center.x + first.x - logicalFirst.x, center.y + first.y - logicalFirst.y};
                    const auto middle = ScreenPos{(first.x + last.x) / 2.0f, (first.y + last.y) / 2.0f};
                    const auto& sprite = sprites.BossAt(boss.GetKind());
                    DrawCharacter(scene.animator, middle, boss, sprite, playerScreenX < middle.x,
                                  WithOpacity(TintAt(scene.effects, boss.GetPosition(), WHITE), opacity), bossBar, CountdownOf(boss));
                    // Voiture étourdie contre le mur : étoiles au-dessus d'elle
                    if (boss.IsDazed()) {
                        const auto starsCenter = ScreenPos{middle.x, middle.y + footOffset - sprite.Height() - starsGap};
                        sprites.EffectAt(EffectSprite::Stars).DrawCentered(starsCenter, 1.0f, false, WHITE);
                    }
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

    core::GridPos Renderer::CellAt(const ScreenPos screen, const ScreenPos focus, const ScreenPos shake) const noexcept {
        return ScreenToGrid(ScreenToWorld(screen, View(focus, shake)), origin);
    }

    CameraView Renderer::View(const ScreenPos focus, const ScreenPos shake) const noexcept {
        const auto shaken = ScreenPos{screenCenter.x + shake.x, screenCenter.y + shake.y};
        if (zoom == minZoom) {
            // Vue fixe : le monde est affiché tel quel (seulement décalé par la secousse)
            return CameraView{screenCenter, shaken, 1.0f};
        }
        return CameraView{focus, shaken, static_cast<float>(zoom)};
    }

    void Renderer::DrawScene(const SceneView& scene, const ScreenPos focus, const ScreenPos shake) const {
        // Tout le monde est dessiné à travers la caméra
        const auto view = View(focus, shake);
        BeginMode2D(Camera2D{Vector2{view.offset.x, view.offset.y}, Vector2{view.target.x, view.target.y}, 0.0f, view.zoom});
        DrawWorld(scene);
        DrawEffects(scene.effects);
        EndMode2D();
    }

    void Renderer::DrawWorld(const SceneView& scene) const {
        const auto& dungeon = scene.dungeon;
        const auto& grid = dungeon.grid;
        const auto index = SceneIndex{scene};
        const auto playerScreenX = ShownAt(scene, scene.player, GridToScreen(scene.player.GetPosition(), origin)).x;

        // Parcours par diagonales (sum = x + y), en gardant y = sum - x dans la grille
        for (auto sum = 0; sum <= grid.GetWidth() + grid.GetHeight() - 2; ++sum) {
            const auto firstX = std::max(0, sum - (grid.GetHeight() - 1));
            const auto lastX = std::min(sum, grid.GetWidth() - 1);
            for (auto x = firstX; x <= lastX; ++x) {
                const auto pos = core::GridPos{x, sum - x};
                const auto center = GridToScreen(pos, origin);
                const auto tile = grid.GetTile(pos).value_or(core::TileType::Empty);
                // Case jamais vue : même décor, en silhouette sombre ; tout juste révélée : du sombre à sa couleur
                const auto hidden = index.IsHidden(pos);
                const auto progress = hidden ? 0.0f : index.RevealAt(pos);
                const auto tint = Blend(fogTint, WHITE, progress);
                switch (tile) {
                    case core::TileType::Floor:
                        if (pos == dungeon.playerStart) {
                            sprites->manhole.DrawOnTile(center, tint);
                        } else {
                            (index.IsCorridor(pos) ? sprites->asphalt : sprites->pavement).DrawOnTile(center, tint);
                        }
                        break;
                    case core::TileType::Stairs:
                        sprites->metro.DrawOnTile(center, tint);
                        break;
                    case core::TileType::Wall:
                        if (index.HidesCorridor(pos)) {
                            // Trottoir bas devant une rue pour la laisser voir
                            sprites->sidewalk.DrawOnTile(center, tint);
                        } else {
                            // Immeuble, transparent s'il cache une entité ou la case visée
                            const auto building = index.HidesImportant(pos) ? seeThroughTint : WHITE;
                            sprites->BuildingAt(pos).DrawOnTile(center, Blend(fogTint, building, progress));
                        }
                        break;
                    case core::TileType::Empty:
                        break;
                }

                // Surcouches et entités juste après leur case : les immeubles placés devant les recouvrent
                if (tile == core::TileType::Floor || tile == core::TileType::Stairs) {
                    DrawTileOverlays(center, index.LayersAt(pos), hidden);
                }
                if (const auto occupant = index.OccupantAt(pos)) {
                    DrawOccupant(scene, *occupant, center, playerScreenX, *sprites, origin, progress);
                }
            }
        }
    }

    void Renderer::DrawEffects(const Effects& effects) const {
        // Particules apparues (dans l'ordre de création), puis textes flottants par-dessus
        for (const auto& particle : effects.GetParticles()) {
            if (HasStarted(particle.time)) {
                sprites->EffectAt(particle.sprite).DrawCentered(PositionOf(particle), ScaleOf(particle), IsFlipped(particle),
                                                               WithOpacity(WHITE, OpacityOf(particle)));
            }
        }
        for (const auto& text : effects.GetFloatingTexts()) {
            if (HasStarted(text.time)) {
                const auto fontSize = text.kind == TextKind::RankUp ? rankUpFontSize : damageFontSize;
                DrawShadowedText(text.text, ScreenPos{text.start.x, text.start.y - RiseOf(text)},
                                 fontSize, WithOpacity(TextColorFor(text.kind), 1.0f - Progress(text.time)));
            }
        }
    }

}
