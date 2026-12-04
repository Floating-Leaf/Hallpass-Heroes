#include "pickup.h"

#include <algorithm>

#include "game.h"
#include "util.h"

namespace {
constexpr size_t kMaxStars = 400;
constexpr float kMergeRadius = 60.0f;
}  // namespace

void DropXpStar(std::vector<XpStar>& stars, Vector2 pos, int value) {
    if (stars.size() >= kMaxStars) {
        // Too many on the floor: fold this one into the closest existing star.
        XpStar* best = nullptr;
        float bestDist = 0.0f;
        for (XpStar& s : stars) {
            if (!s.alive) continue;
            float d = Vector2DistanceSqr(s.pos, pos);
            if (!best || d < bestDist) {
                best = &s;
                bestDist = d;
            }
        }
        if (best) {
            best->value += value;
            return;
        }
    } else {
        // Light merging so dense kill zones don't carpet the floor.
        for (XpStar& s : stars) {
            if (s.alive && !s.magnetized && Vector2DistanceSqr(s.pos, pos) < kMergeRadius * kMergeRadius * 0.1f) {
                s.value += value;
                return;
            }
        }
    }
    XpStar s;
    s.pos = pos;
    s.value = value;
    stars.push_back(s);
}

int UpdateXpStars(Game& game, float dt) {
    const Player& player = game.player;
    const bool magnet = game.magnetTimer > 0.0f;
    int collected = 0;
    for (XpStar& s : game.xpStars) {
        if (!s.alive) continue;
        Vector2 to = Vector2Subtract(player.pos, s.pos);
        float dist = Vector2Length(to);

        if (!s.magnetized && (magnet || dist <= player.pickupRadius)) {
            s.magnetized = true;
            s.speed = 150.0f;
        }
        if (s.magnetized) {
            s.speed += 1400.0f * dt;
            float step = fminf(s.speed * dt, dist);
            s.pos = Vector2Add(s.pos, Vector2Scale(util::SafeNormalize(to), step));
            dist -= step;
        }
        if (dist <= player.radius) {
            s.alive = false;
            collected += s.value;
        }
    }
    game.xpStars.erase(std::remove_if(game.xpStars.begin(), game.xpStars.end(),
                                      [](const XpStar& s) { return !s.alive; }),
                       game.xpStars.end());
    return collected;
}

int UpdateChests(Game& game) {
    int opened = 0;
    for (Chest& c : game.chests) {
        if (!c.alive) continue;
        float touch = game.player.radius + 20.0f;
        if (Vector2DistanceSqr(c.pos, game.player.pos) <= touch * touch) {
            c.alive = false;
            ++opened;
        }
    }
    game.chests.erase(
        std::remove_if(game.chests.begin(), game.chests.end(), [](const Chest& c) { return !c.alive; }),
        game.chests.end());
    return opened;
}

int UpdateSpecialPickups(Game& game, float dt) {
    const Player& player = game.player;
    int collected = 0;
    for (SpecialPickup& r : game.specialPickups) {
        Vector2 to = Vector2Subtract(player.pos, r.pos);
        float dist = Vector2Length(to);
        if (!r.magnetized && dist <= player.pickupRadius) {
            r.magnetized = true;
            r.speed = 150.0f;
        }
        if (r.magnetized) {
            r.speed += 1400.0f * dt;
            float step = fminf(r.speed * dt, dist);
            r.pos = Vector2Add(r.pos, Vector2Scale(util::SafeNormalize(to), step));
            dist -= step;
        }
        if (dist <= player.radius + 6.0f) {
            r.alive = false;
            ++collected;
            game.CollectSpecial(r.kind);
        }
    }
    game.specialPickups.erase(std::remove_if(game.specialPickups.begin(), game.specialPickups.end(),
                                             [](const SpecialPickup& r) { return !r.alive; }),
                              game.specialPickups.end());
    return collected;
}
