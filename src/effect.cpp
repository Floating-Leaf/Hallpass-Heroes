#include "effect.h"

#include <algorithm>

#include "util.h"

void UpdateEffects(std::vector<VisualEffect>& effects, float dt) {
    for (VisualEffect& e : effects) e.time += dt;
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                                 [](const VisualEffect& e) { return e.time >= e.duration; }),
                  effects.end());
}

void AddDamageNumber(std::vector<DamageNumber>& numbers, Vector2 pos, float amount, bool crit) {
    constexpr size_t kMaxNumbers = 120;
    if (numbers.size() >= kMaxNumbers) numbers.erase(numbers.begin());
    DamageNumber n;
    n.pos = {pos.x + util::RandFloat(-10.0f, 10.0f), pos.y + util::RandFloat(-6.0f, 4.0f)};
    n.amount = amount;
    n.crit = crit;
    numbers.push_back(n);
}

void UpdateDamageNumbers(std::vector<DamageNumber>& numbers, float dt) {
    for (DamageNumber& n : numbers) {
        n.time += dt;
        n.pos.y -= 40.0f * dt;
    }
    numbers.erase(std::remove_if(numbers.begin(), numbers.end(),
                                 [](const DamageNumber& n) { return n.time >= DamageNumber::kDuration; }),
                  numbers.end());
}
