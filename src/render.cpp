#include "render.h"

#include <cmath>

#include "config.h"
#include "util.h"

namespace render {

namespace {

constexpr Color kTileA{222, 214, 194, 255};
constexpr Color kTileB{204, 197, 180, 255};
constexpr Color kGrout{180, 172, 156, 255};
constexpr Color kSpeck{170, 160, 145, 255};
constexpr Color kWall{92, 70, 58, 255};

// Cheap deterministic hash so each tile always gets the same speckles.
unsigned int TileHash(int x, int y) {
    unsigned int h = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

}  // namespace

void DrawTextCentered(const char* text, Vector2 center, int fontSize, Color color) {
    int w = MeasureText(text, fontSize);
    DrawText(text, static_cast<int>(center.x - w * 0.5f), static_cast<int>(center.y - fontSize * 0.5f), fontSize,
             color);
}

void DrawFloor(const Camera2D& camera) {
    const float halfW = camera.offset.x / camera.zoom;
    const float halfH = camera.offset.y / camera.zoom;
    const float ext = cfg::kMapHalfExtent;
    const float ts = cfg::kTileSize;

    float left = fmaxf(camera.target.x - halfW, -ext);
    float right = fminf(camera.target.x + halfW, ext);
    float top = fmaxf(camera.target.y - halfH, -ext);
    float bottom = fminf(camera.target.y + halfH, ext);

    int x0 = static_cast<int>(std::floor(left / ts));
    int x1 = static_cast<int>(std::ceil(right / ts));
    int y0 = static_cast<int>(std::floor(top / ts));
    int y1 = static_cast<int>(std::ceil(bottom / ts));

    for (int ty = y0; ty < y1; ++ty) {
        for (int tx = x0; tx < x1; ++tx) {
            float px = tx * ts;
            float py = ty * ts;
            if (px >= ext || py >= ext || px + ts <= -ext || py + ts <= -ext) continue;

            Color c = ((tx + ty) & 1) ? kTileA : kTileB;
            DrawRectangleV({px, py}, {ts, ts}, c);

            unsigned int h = TileHash(tx, ty);
            for (int s = 0; s < 3; ++s) {
                float sx = px + 6 + static_cast<float>((h >> (s * 8)) % 52);
                float sy = py + 6 + static_cast<float>((h >> (s * 8 + 4)) % 52);
                DrawRectangleV({sx, sy}, {2, 2}, kSpeck);
            }
            DrawRectangleLinesEx({px, py, ts, ts}, 1.0f, kGrout);
        }
    }

    // Classroom walls around the map edge.
    const float wall = 24.0f;
    DrawRectangleLinesEx({-ext - wall, -ext - wall, 2 * (ext + wall), 2 * (ext + wall)}, wall, kWall);
}

void DrawPlayer(const Player& player) {
    const bool hurt = player.hurtTimer > 0.0f;
    const Color body = hurt ? Color{235, 80, 80, 255} : Color{70, 130, 220, 255};

    // Backpack peeking out behind the player, opposite the facing direction.
    Vector2 back = Vector2Subtract(player.pos, Vector2Scale(player.facing, player.radius * 0.7f));
    DrawCircleV(back, player.radius * 0.6f, Color{200, 90, 50, 255});

    DrawCircleV(player.pos, player.radius, body);
    DrawCircleLinesV(player.pos, player.radius, Color{30, 40, 70, 255});

    // Facing indicator.
    Vector2 nose = Vector2Add(player.pos, Vector2Scale(player.facing, player.radius * 0.6f));
    DrawCircleV(nose, 4.0f, RAYWHITE);

    DrawTextCentered("ME", {player.pos.x, player.pos.y - player.radius - 10}, 10, Color{30, 40, 70, 255});
}

void DrawEnemy(const Enemy& enemy) {
    const EnemyDef& def = GetEnemyDef(enemy.type);
    const float s = enemy.size;
    Rectangle rect{enemy.pos.x - s * 0.5f, enemy.pos.y - s * 0.5f, s, s};

    Color fill = enemy.hitFlash > 0.0f ? Color{255, 120, 120, 255} : def.color;
    DrawRectangleRec(rect, fill);
    // Ruled lines so it reads as paper.
    for (float ly = rect.y + s * 0.3f; ly < rect.y + s - 3; ly += s * 0.22f) {
        DrawLineV({rect.x + 3, ly}, {rect.x + s - 3, ly}, Color{150, 180, 220, 255});
    }
    DrawRectangleLinesEx(rect, 2.0f, Color{60, 60, 70, 255});
    DrawTextCentered(def.label, enemy.pos, static_cast<int>(s * 0.4f), Color{200, 40, 40, 255});

    // Small HP bar once damaged.
    if (enemy.hp < enemy.maxHp) {
        float frac = fmaxf(0.0f, enemy.hp / enemy.maxHp);
        Rectangle bar{rect.x, rect.y - 6, s, 3};
        DrawRectangleRec(bar, Color{60, 20, 20, 200});
        DrawRectangleRec({bar.x, bar.y, bar.width * frac, bar.height}, Color{230, 60, 60, 255});
    }
}

void DrawProjectile(const Projectile& p) {
    switch (p.kind) {
        case ProjectileKind::Pencil: {
            float angle = atan2f(p.vel.y, p.vel.x) * RAD2DEG;
            // Yellow body with a dark tip and pink eraser.
            DrawRectanglePro({p.pos.x, p.pos.y, 22, 6}, {11, 3}, angle, Color{250, 200, 40, 255});
            Vector2 dir = util::SafeNormalize(p.vel);
            DrawCircleV(Vector2Add(p.pos, Vector2Scale(dir, 11)), 3.0f, Color{60, 50, 40, 255});
            DrawCircleV(Vector2Subtract(p.pos, Vector2Scale(dir, 11)), 3.0f, Color{240, 140, 160, 255});
            break;
        }
    }
}

}  // namespace render
