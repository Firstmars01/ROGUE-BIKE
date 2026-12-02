// Module core.skills (implémentation).
module;
import std;

module core.skills;

namespace core {

    namespace {
        // Renvoie la position de bonus dans allSkillBonuses
        std::size_t IndexOf(const SkillBonus bonus) noexcept {
            return static_cast<std::size_t>(bonus);
        }

        // Renvoie duration réduite de percent %
        Seconds ReducedBy(const Seconds duration, const int percent) noexcept {
            return duration * static_cast<float>(100 - percent) / 100.0f;
        }
    }

    bool IsApplicable(const SkillBonus bonus, const Attack& attack) noexcept {
        switch (bonus) {
            case SkillBonus::Area:
                return attack.shape != AreaShape::Single && attack.radius < maxAreaRadius;
            case SkillBonus::Range:
                return attack.range > 0 && attack.range < maxRange;
            case SkillBonus::Cooldown:
                return attack.cooldown > minCooldown;
            case SkillBonus::Lock:
                return attack.lockDuration > Seconds{0.0f};
            case SkillBonus::Damage:
            case SkillBonus::Burn:
            case SkillBonus::Stun:
            case SkillBonus::Knockback:
            case SkillBonus::Lifesteal:
                return true;
        }
        return false;
    }

    void Burn::Ignite(const int total) noexcept {
        if (total <= 0) {
            return;
        }
        // Une nouvelle brûlure s'ajoute à la précédente et repart pour toute sa durée
        damageLeft = std::min(damageLeft + std::min(total, maxBurnDamage), maxBurnDamage);
        ticksLeft = burnTicks;
        clock = Seconds{0.0f};
    }

    int Burn::Advance(const Seconds elapsed) noexcept {
        if (!IsActive()) {
            return 0;
        }
        clock += std::max(Seconds{0.0f}, elapsed);
        const auto period = burnDuration / static_cast<float>(burnTicks);
        auto due = 0;
        // Au plus burnTicks tours : boucle bornée même pour une très longue durée
        while (ticksLeft > 0 && clock >= period) {
            clock -= period;
            const auto tick = damageLeft / ticksLeft;
            due += tick;
            damageLeft -= tick;
            --ticksLeft;
        }
        if (ticksLeft == 0) {
            damageLeft = 0;
            clock = Seconds{0.0f};
        }
        return due;
    }

    bool Burn::IsActive() const noexcept {
        return ticksLeft > 0;
    }

    int SkillProgress::AddDamage(const int amount) noexcept {
        // Cumul borné au dernier seuil : pas de dépassement d'entier, même après une très longue partie
        const auto rankBefore = GetRank();
        damage = std::min(damage + std::clamp(amount, 0, rankThresholds.back()), rankThresholds.back());
        return GetRank() - rankBefore;
    }

    int SkillProgress::GetDamage() const noexcept {
        return damage;
    }

    int SkillProgress::GetRank() const noexcept {
        return RankForDamage(damage);
    }

    float SkillProgress::RankProgress() const noexcept {
        const auto rank = GetRank();
        if (rank >= maxSkillRank) {
            return 1.0f;
        }
        // Avancement entre le seuil atteint (0 au départ) et le seuil suivant
        const auto from = rank == 0 ? 0 : rankThresholds[static_cast<std::size_t>(rank - 1)];
        const auto to = rankThresholds[static_cast<std::size_t>(rank)];
        return static_cast<float>(damage - from) / static_cast<float>(to - from);
    }

    int SkillProgress::PendingChoices() const noexcept {
        return GetRank() - chosenCount;
    }

    bool SkillProgress::Has(const SkillBonus bonus) const noexcept {
        const auto index = IndexOf(bonus);
        return index < chosen.size() && chosen[index];
    }

    bool SkillProgress::ApplyBonus(const SkillBonus bonus) noexcept {
        // Refusé : aucun choix en attente, bonus inconnu ou déjà pris
        const auto index = IndexOf(bonus);
        if (PendingChoices() <= 0 || index >= chosen.size() || chosen[index]) {
            return false;
        }
        chosen[index] = true;
        ++chosenCount;
        return true;
    }

    Attack EffectiveAttack(const Attack& base, const SkillProgress& progress) noexcept {
        auto attack = base;
        if (progress.Has(SkillBonus::Damage)) {
            attack.damage = base.damage + PercentOf(base.damage, damageBonusPercent);
        }
        if (progress.Has(SkillBonus::Cooldown)) {
            // Jamais sous le minimum, mais jamais plus long que la recharge de base
            attack.cooldown = std::min(base.cooldown, std::max(minCooldown, ReducedBy(base.cooldown, cooldownBonusPercent)));
        }
        if (progress.Has(SkillBonus::Area) && base.shape != AreaShape::Single) {
            attack.radius = std::min(base.radius + 1, std::max(base.radius, maxAreaRadius));
        }
        if (progress.Has(SkillBonus::Range) && base.range > 0) {
            attack.range = std::min(base.range + 1, std::max(base.range, maxRange));
        }
        if (progress.Has(SkillBonus::Lock)) {
            attack.lockDuration = ReducedBy(base.lockDuration, lockBonusPercent);
        }
        return attack;
    }

    std::vector<SkillBonus> DrawOffers(const SkillProgress& progress, const Attack& base, std::mt19937& random) {
        // Candidats : bonus pas encore pris et utiles pour cette attaque, mélangés, puis on garde les premiers
        auto candidates = std::vector<SkillBonus>{};
        for (const auto bonus : allSkillBonuses) {
            if (!progress.Has(bonus) && IsApplicable(bonus, base)) {
                candidates.push_back(bonus);
            }
        }
        std::ranges::shuffle(candidates, random);
        candidates.resize(std::min(candidates.size(), upgradeOfferCount));
        return candidates;
    }

}
