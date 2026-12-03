// Tests unitaires du module core.entities : points de vie, déplacement, attaques et immobilisation
// du joueur, compteurs des ennemis et du boss, polymorphisme.
#include <catch2/catch_all.hpp>
#include <memory>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import core.bosses;
import core.characters;
import core.pathfinding;
import core.skills;

using namespace core;

// Zone de test : 7x2 cases de sol, avec un mur en (3,1)
//   ligne 0 : . . . . . . .
//   ligne 1 : . . . # . . .
static Grid MakeTestArea() {
    auto grid = Grid{7, 2};
    for (auto y = 0; y < 2; ++y) {
        for (auto x = 0; x < 7; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    grid.SetTile(GridPos{3, 1}, TileType::Wall);
    return grid;
}

// ----- Points de vie -----

TEST_CASE("Points de vie de depart : joueur 100, ennemi 75, boss 1000", "[entities]") {
    REQUIRE(Biker{GridPos{0, 0}}.GetHealth() == 100);
    REQUIRE(Enemy{GridPos{0, 0}, EnemyKind::Fast}.GetHealth() == 75);
    REQUIRE(GangLeader{GridPos{0, 0}}.GetHealth() == 1000);
}

TEST_CASE("TakeDamage retire des PV sans descendre sous zero, degats negatifs ignores", "[entities]") {
    auto enemy = Enemy{GridPos{0, 0}, EnemyKind::Heavy};
    enemy.TakeDamage(30);
    enemy.TakeDamage(-20);
    REQUIRE(enemy.GetHealth() == 45);
    REQUIRE(enemy.GetMaxHealth() == 75);
    REQUIRE(enemy.IsAlive());

    enemy.TakeDamage(1000);
    REQUIRE(enemy.GetHealth() == 0);
    REQUIRE_FALSE(enemy.IsAlive());
}

// ----- Déplacement du joueur -----

TEST_CASE("TryMoveTo teleporte le joueur dans sa zone de portee", "[player]") {
    const auto grid = MakeTestArea();
    auto player = Biker{GridPos{0, 0}};

    REQUIRE(player.TryMoveTo(grid, GridPos{4, 0}, {}, false));   // 4 pas exactement
    REQUIRE(player.GetPosition() == GridPos{4, 0});
}

TEST_CASE("TryMoveTo refuse une case trop loin, un mur, un obstacle ou la case actuelle", "[player]") {
    const auto grid = MakeTestArea();
    auto player = Biker{GridPos{0, 0}};
    const auto obstacles = std::vector<GridPos>{GridPos{2, 0}};

    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{5, 0}, {}, false));          // 5 pas : trop loin
    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{3, 1}, {}, false));          // mur
    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{0, 0}, {}, false));          // case actuelle
    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{2, 0}, obstacles, false));   // case d'un ennemi
    REQUIRE(player.GetPosition() == GridPos{0, 0});
}

TEST_CASE("En combat, deux deplacements sont espaces d'au moins moveDelay", "[player]") {
    const auto grid = MakeTestArea();
    auto player = Biker{GridPos{0, 0}};

    REQUIRE(player.TryMoveTo(grid, GridPos{1, 0}, {}, true));
    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{2, 0}, {}, true));   // délai non écoulé
    player.Update(Player::moveDelay);
    REQUIRE(player.TryMoveTo(grid, GridPos{2, 0}, {}, true));
}

TEST_CASE("Hors combat, les deplacements s'enchainent sans delai", "[player]") {
    const auto grid = MakeTestArea();
    auto player = Biker{GridPos{0, 0}};

    REQUIRE(player.TryMoveTo(grid, GridPos{1, 0}, {}, false));
    REQUIRE(player.TryMoveTo(grid, GridPos{2, 0}, {}, false));
}

// ----- Attaques du joueur -----

TEST_CASE("Le joueur dispose de ses 3 attaques, toutes pretes au depart", "[player]") {
    const auto player = Biker{GridPos{0, 0}};
    REQUIRE(Biker::attacks[0].name == helmetStrike.name);
    REQUIRE(Biker::attacks[1].name == hornBlast.name);
    REQUIRE(Biker::attacks[2].name == molotov.name);
    for (auto index = std::size_t{0}; index < Biker::attacks.size(); ++index) {
        REQUIRE(player.CanUseAttack(index));
    }
    REQUIRE_FALSE(player.CanUseAttack(3));   // index invalide
}

TEST_CASE("Une attaque relance son cooldown et immobilise le joueur", "[player]") {
    const auto grid = MakeTestArea();
    auto player = Biker{GridPos{0, 0}};

    REQUIRE(player.TryUseAttack(2));   // cocktail : cooldown 5 s, immobilisation 2 s
    REQUIRE_FALSE(player.CanUseAttack(2));
    REQUIRE(player.CanUseAttack(0));   // les autres attaques restent disponibles
    REQUIRE(player.AttackCooldownRemaining(2).count() == Catch::Approx(5.0f));
    REQUIRE(player.IsLocked());
    REQUIRE_FALSE(player.TryMoveTo(grid, GridPos{1, 0}, {}, false));   // immobilisé

    player.Update(Seconds{2.0f});
    REQUIRE_FALSE(player.IsLocked());
    REQUIRE(player.TryMoveTo(grid, GridPos{1, 0}, {}, false));
    REQUIRE_FALSE(player.TryUseAttack(2));   // cooldown encore en cours (3 s)

    player.Update(Seconds{3.0f});
    REQUIRE(player.TryUseAttack(2));
}

TEST_CASE("MakePlayer cree le motard, utilisable a travers Player", "[player]") {
    const auto grid = MakeTestArea();
    const auto player = MakePlayer(CharacterKind::Biker, GridPos{1, 1});
    const Player& base = *player;   // appels virtuels à travers la classe de base

    REQUIRE(base.GetName() == "Motard");
    REQUIRE(base.GetSpeed() == 4);
    REQUIRE(base.GetHealth() == Player::startHealth);
    REQUIRE(base.GetAttacks()[0].id == AttackId::HelmetStrike);
    REQUIRE(base.GetAttacks()[2].id == AttackId::Molotov);
    // Zone du motard : la marche (même résultat que ReachableTiles)
    REQUIRE(base.MoveTiles(grid, {GridPos{2, 1}}) == ReachableTiles(grid, GridPos{1, 1}, 4, {GridPos{2, 1}}));
}

TEST_CASE("Une attaque d'index invalide est refusee", "[player]") {
    auto player = Biker{GridPos{0, 0}};
    REQUIRE_FALSE(player.TryUseAttack(7));
    REQUIRE_FALSE(player.IsLocked());
    REQUIRE(player.AttackCooldownRemaining(7).count() == Catch::Approx(0.0f));
}

// ----- Ennemis et boss -----

TEST_CASE("Le type d'un ennemi determine son attaque", "[enemies]") {
    const auto fast = Enemy{GridPos{0, 0}, EnemyKind::Fast};
    const auto heavy = Enemy{GridPos{0, 0}, EnemyKind::Heavy};

    REQUIRE(fast.GetKind() == EnemyKind::Fast);
    REQUIRE(fast.GetAttackType().name == knifeStab.name);
    REQUIRE(fast.GetName() == "Voyou rapide");
    REQUIRE(heavy.GetAttackType().name == batSwing.name);
    REQUIRE(heavy.GetName() == "Voyou costaud");
}

TEST_CASE("Le compteur d'un ennemi ne tourne qu'une fois active", "[enemies]") {
    auto enemy = Enemy{GridPos{0, 0}, EnemyKind::Fast};   // couteau : 2 s

    enemy.Update(Seconds{10.0f});
    REQUIRE_FALSE(enemy.IsActive());
    REQUIRE_FALSE(enemy.IsReadyToStrike());

    enemy.Activate();
    REQUIRE(enemy.TimeBeforeStrike().count() == Catch::Approx(2.0f));
    enemy.Update(Seconds{1.5f});
    REQUIRE_FALSE(enemy.IsReadyToStrike());
    enemy.Update(Seconds{0.5f});
    REQUIRE(enemy.IsReadyToStrike());

    // Réactiver ne relance pas le compteur ; Rearm le relance
    enemy.Activate();
    REQUIRE(enemy.IsReadyToStrike());
    enemy.Rearm();
    REQUIRE_FALSE(enemy.IsReadyToStrike());
    REQUIRE(enemy.TimeBeforeStrike().count() == Catch::Approx(2.0f));
}

TEST_CASE("Le boss occupe un carre de 2x2 cases et frappe avec l'onde de choc", "[boss]") {
    const auto boss = GangLeader{GridPos{4, 6}};

    REQUIRE(boss.GetName() == "Chef de gang");
    REQUIRE(boss.GetAttackType().name == shockwave.name);
    REQUIRE(boss.OccupiedTiles() == std::vector<GridPos>{GridPos{4, 6}, GridPos{5, 6}, GridPos{4, 7}, GridPos{5, 7}});
}

// ----- Polymorphisme -----

TEST_CASE("Joueur, civil, ennemis et boss se manipulent ensemble via Entity", "[entities]") {
    auto entities = std::vector<std::unique_ptr<Entity>>{};
    entities.push_back(std::make_unique<Biker>(GridPos{0, 0}));
    entities.push_back(std::make_unique<Enemy>(GridPos{1, 0}, EnemyKind::Heavy));
    entities.push_back(std::make_unique<GangLeader>(GridPos{2, 0}));
    entities.push_back(std::make_unique<Civilian>(GridPos{3, 0}, Seconds{0.0f}));

    // Appels virtuels : chaque classe dérivée répond avec son propre nom
    REQUIRE(entities[0]->GetName() == "Motard");
    REQUIRE(entities[1]->GetName() == "Voyou costaud");
    REQUIRE(entities[2]->GetName() == "Chef de gang");
    REQUIRE(entities[3]->GetName() == "Joggeur");
}

// ----- Civil -----

TEST_CASE("Heal rend des PV sans depasser le maximum ni ranimer", "[entities]") {
    auto player = Biker{GridPos{0, 0}};
    player.TakeDamage(30);
    player.Heal(10);
    REQUIRE(player.GetHealth() == 80);
    player.Heal(-5);                      // valeur négative ignorée
    REQUIRE(player.GetHealth() == 80);
    player.Heal(50);
    REQUIRE(player.GetHealth() == 100);   // borné au maximum
    player.TakeDamage(100);
    player.Heal(10);
    REQUIRE_FALSE(player.IsAlive());      // un mort reste mort
}

TEST_CASE("Un civil a 30 PV, se blesse et meurt", "[civilian]") {
    auto civilian = Civilian{GridPos{4, 5}, Seconds{0.0f}};
    REQUIRE(civilian.GetPosition() == GridPos{4, 5});
    REQUIRE(civilian.GetHealth() == 30);
    REQUIRE(civilian.GetMaxHealth() == 30);

    civilian.TakeDamage(25);
    REQUIRE(civilian.GetHealth() == 5);
    civilian.TakeDamage(25);
    REQUIRE(civilian.GetHealth() == 0);
    REQUIRE_FALSE(civilian.IsAlive());
}

TEST_CASE("Un civil attend son premier pas, puis moveDelay entre deux pas", "[civilian]") {
    auto civilian = Civilian{GridPos{0, 0}, Seconds{0.5f}};
    REQUIRE_FALSE(civilian.IsReadyToMove());
    civilian.Update(Seconds{0.5f});
    REQUIRE(civilian.IsReadyToMove());

    civilian.RestartMove();
    civilian.Update(Seconds{0.5f});
    REQUIRE_FALSE(civilian.IsReadyToMove());
    civilian.Update(Civilian::moveDelay - Seconds{0.5f});
    REQUIRE(civilian.IsReadyToMove());
}

// ----- Difficulté par étage -----

TEST_CASE("ScaleForLevel ajoute 10 % par etage apres le premier", "[levels]") {
    STATIC_REQUIRE(ScaleForLevel(100, 1) == 100);
    STATIC_REQUIRE(ScaleForLevel(100, 2) == 110);
    STATIC_REQUIRE(ScaleForLevel(1000, 5) == 1400);
    STATIC_REQUIRE(ScaleForLevel(75, 2) == 82);    // arrondi à l'entier inférieur
    STATIC_REQUIRE(ScaleForLevel(100, 0) == 100);  // étage invalide : étage 1
    STATIC_REQUIRE(ScaledForLevel(shockwave, 3).damage == 48);
    STATIC_REQUIRE(ScaledForLevel(shockwave, 3).radius == shockwave.radius);
}

TEST_CASE("Un ennemi et le boss d'un etage profond ont plus de PV", "[levels]") {
    REQUIRE(Enemy{GridPos{0, 0}, EnemyKind::Fast, 2}.GetHealth() == 82);
    REQUIRE(Enemy{GridPos{0, 0}, EnemyKind::Fast}.GetHealth() == 75);
    REQUIRE(GangLeader{GridPos{0, 0}, 4}.GetHealth() == 1300);
}

// ----- Progression des attaques -----

TEST_CASE("GetEffectiveAttack renvoie l'attaque amelioree, ou rien pour un index invalide", "[player][skills]") {
    auto player = Biker{GridPos{0, 0}};
    REQUIRE(player.GetEffectiveAttack(0)->damage == helmetStrike.damage);   // sans bonus
    REQUIRE_FALSE(player.GetEffectiveAttack(3).has_value());

    REQUIRE(player.AddSkillDamage(0, 100) == 1);                            // rang 1 : un choix
    REQUIRE(player.ApplySkillBonus(0, SkillBonus::Damage));
    REQUIRE(player.GetEffectiveAttack(0)->damage == helmetStrike.damage + PercentOf(helmetStrike.damage, damageBonusPercent));
    REQUIRE(player.GetAttacks()[0].damage == helmetStrike.damage);         // l'attaque de base ne change pas
}

TEST_CASE("La progression refuse les index invalides", "[player][skills]") {
    auto player = Biker{GridPos{0, 0}};
    REQUIRE(player.AddSkillDamage(5, 500) == 0);
    REQUIRE_FALSE(player.ApplySkillBonus(5, SkillBonus::Damage));
    REQUIRE_FALSE(player.ApplySkillBonus(0, SkillBonus::Damage));           // aucun choix en attente
}

TEST_CASE("TryUseAttack utilise la recharge et l'immobilisation ameliorees", "[player][skills]") {
    auto skills = Player::Skills{};
    skills[2].AddDamage(300);                                              // cocktail : rang 2
    REQUIRE(skills[2].ApplyBonus(SkillBonus::Cooldown));
    REQUIRE(skills[2].ApplyBonus(SkillBonus::Lock));
    auto player = Biker{GridPos{0, 0}};
    player.SetSkills(skills);

    REQUIRE(player.TryUseAttack(2));
    REQUIRE(player.AttackCooldownRemaining(2).count() == Catch::Approx(3.75f));   // 5 s - 25 %
    player.Update(Seconds{1.4f});                                          // immobilisation : 2 s - 30 % = 1,4 s
    REQUIRE_FALSE(player.IsLocked());
}

TEST_CASE("Un adversaire etourdi frappe plus tard, seulement s'il est actif", "[hostile][skills]") {
    auto enemy = Enemy{GridPos{0, 0}, EnemyKind::Fast};
    enemy.Delay(stunDelay);                                    // inactif : sans effet
    enemy.Activate();
    REQUIRE(enemy.TimeBeforeStrike().count() == Catch::Approx(knifeStab.cooldown.count()));
    enemy.Delay(stunDelay);
    REQUIRE(enemy.TimeBeforeStrike().count() == Catch::Approx((knifeStab.cooldown + stunDelay).count()));
}

TEST_CASE("Un adversaire en feu renvoie les degats de brulure et retient l'attaque responsable", "[hostile][skills]") {
    auto enemy = Enemy{GridPos{0, 0}, EnemyKind::Heavy};
    REQUIRE(enemy.AdvanceBurn(burnDuration) == 0);            // ne brûle pas
    enemy.Ignite(12, 2);
    REQUIRE(enemy.GetBurnSource() == 2);
    REQUIRE(enemy.AdvanceBurn(burnDuration) == 12);
    REQUIRE(enemy.AdvanceBurn(burnDuration) == 0);            // brûlure terminée
    REQUIRE(enemy.GetHealth() == Enemy::startHealth);         // les PV sont retirés par la partie
}

// ----- Identifiants -----

TEST_CASE("Un identifiant s'attribue une seule fois, et jamais 0", "[entities][ids]") {
    auto enemy = Enemy{GridPos{0, 0}, EnemyKind::Fast};
    REQUIRE(enemy.GetId() == 0);                  // pas encore attribué
    enemy.AssignId(0);
    REQUIRE(enemy.GetId() == 0);                  // 0 ignoré
    enemy.AssignId(7);
    REQUIRE(enemy.GetId() == 7);
    enemy.AssignId(9);
    REQUIRE(enemy.GetId() == 7);                  // ne change plus
}
