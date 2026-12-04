#include "effect.h"

#include <algorithm>

void UpdateEffects(std::vector<VisualEffect>& effects, float dt) {
    for (VisualEffect& e : effects) e.time += dt;
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                                 [](const VisualEffect& e) { return e.time >= e.duration; }),
                  effects.end());
}
