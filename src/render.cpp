#include "render.h"

#include <cmath>
#include <cstdio>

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
    // Screen half-size plus a margin, so screen shake never reveals an edge.
    const float halfW = (cfg::kScreenWidth * 0.5f + 32.0f) / camera.zoom;
    const float halfH = (cfg::kScreenHeight * 0.5f + 32.0f) / camera.zoom;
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

namespace {

constexpr Color kGrassA{88, 138, 62, 255};
constexpr Color kGrassB{80, 128, 57, 255};
constexpr Color kMud{112, 84, 52, 255};
constexpr Color kMudDark{88, 64, 40, 255};
constexpr Color kFern{48, 104, 44, 255};
constexpr Color kFernLight{96, 160, 70, 255};
constexpr Color kTrunk{120, 86, 52, 255};
constexpr Color kTrunkDark{92, 64, 38, 255};
constexpr Color kFrond{40, 112, 52, 255};
constexpr Color kFrondLight{70, 150, 70, 255};
constexpr Color kJungleEdge{24, 58, 30, 255};

// A palm-like tree: a curved trunk of stacked segments and a crown of leaf blades.
void DrawPalm(Vector2 base, float height, float lean, unsigned int h) {
    const int segments = 7;
    Vector2 top = base;
    for (int i = 0; i < segments; ++i) {
        float t = static_cast<float>(i) / segments;
        Vector2 p{base.x + lean * t * t * height, base.y - t * height};
        DrawCircleV(p, 7.5f - t * 2.5f, (i % 2) ? kTrunk : kTrunkDark);
        top = p;
    }
    // Shadow under the crown so it reads as tall.
    DrawEllipse(static_cast<int>(base.x + 18), static_cast<int>(base.y + 4), 34, 12, Color{0, 30, 0, 60});
    const int fronds = 7;
    float spin = static_cast<float>(h % 360) * DEG2RAD;
    for (int i = 0; i < fronds; ++i) {
        float a = spin + i * (2.0f * PI / fronds);
        Vector2 dir = util::FromAngle(a);
        Vector2 side{-dir.y, dir.x};
        float len = 38.0f + static_cast<float>((h >> (i * 3)) % 14);
        Vector2 tip = Vector2Add(top, Vector2Add(Vector2Scale(dir, len), {0.0f, 10.0f}));  // droop
        Vector2 l = Vector2Add(top, Vector2Add(Vector2Scale(dir, len * 0.45f), Vector2Scale(side, 8.0f)));
        Vector2 r = Vector2Add(top, Vector2Subtract(Vector2Scale(dir, len * 0.45f), Vector2Scale(side, 8.0f)));
        Color c = (i % 2) ? kFrond : kFrondLight;
        DrawTriangle(top, l, tip, c);
        DrawTriangle(top, tip, l, c);
        DrawTriangle(top, r, tip, c);
        DrawTriangle(top, tip, r, c);
        DrawLineEx(top, tip, 1.5f, Color{30, 80, 36, 255});
    }
    DrawCircleV({top.x - 4, top.y + 3}, 4.0f, Color{110, 80, 40, 255});  // coconuts
    DrawCircleV({top.x + 4, top.y + 4}, 4.0f, Color{100, 70, 35, 255});
}

void DrawFernTuft(Vector2 c, unsigned int h) {
    const int blades = 5;
    for (int i = 0; i < blades; ++i) {
        float a = -PI * 0.5f + (static_cast<float>(i) - 2.0f) * 0.45f + static_cast<float>(h % 7) * 0.03f;
        Vector2 dir = util::FromAngle(a);
        Vector2 tip = Vector2Add(c, Vector2Scale(dir, 12.0f + static_cast<float>((h >> i) % 6)));
        DrawLineEx(c, tip, 3.0f, (i % 2) ? kFern : kFernLight);
    }
}

}  // namespace

void DrawJungleFloor(const Camera2D& camera) {
    // Extra margin so palm crowns from tiles just off-screen still show.
    const float halfW = (cfg::kScreenWidth * 0.5f + 32.0f) / camera.zoom;
    const float halfH = (cfg::kScreenHeight * 0.5f + 32.0f) / camera.zoom;
    const float ext = cfg::kMapHalfExtent;
    const float ts = cfg::kTileSize;
    const float decoMargin = ts * 2.0f;

    float left = fmaxf(camera.target.x - halfW, -ext);
    float right = fminf(camera.target.x + halfW, ext);
    float top = fmaxf(camera.target.y - halfH, -ext);
    float bottom = fminf(camera.target.y + halfH, ext);
    int x0 = static_cast<int>(std::floor(left / ts));
    int x1 = static_cast<int>(std::ceil(right / ts));
    int y0 = static_cast<int>(std::floor(top / ts));
    int y1 = static_cast<int>(std::ceil(bottom / ts));

    auto inMap = [&](int tx, int ty) {
        float px = tx * ts;
        float py = ty * ts;
        return !(px >= ext || py >= ext || px + ts <= -ext || py + ts <= -ext);
    };

    // Pass 1: grass, mud and small plants.
    for (int ty = y0; ty < y1; ++ty) {
        for (int tx = x0; tx < x1; ++tx) {
            if (!inMap(tx, ty)) continue;
            float px = tx * ts;
            float py = ty * ts;
            unsigned int h = TileHash(tx, ty);
            DrawRectangleV({px, py}, {ts, ts}, ((tx + ty) & 1) ? kGrassA : kGrassB);
            for (int g = 0; g < 4; ++g) {  // grass flecks
                float gx = px + 4 + static_cast<float>((h >> (g * 7)) % 56);
                float gy = py + 4 + static_cast<float>((h >> (g * 7 + 3)) % 56);
                DrawLineEx({gx, gy}, {gx + 1.5f, gy - 5.0f}, 1.5f, Color{62, 108, 46, 255});
            }
            unsigned int roll = h % 100;
            if (roll < 12) {
                // Mud puddle.
                float mx = px + ts * 0.5f + static_cast<float>(static_cast<int>((h >> 8) % 17) - 8);
                float my = py + ts * 0.5f + static_cast<float>(static_cast<int>((h >> 12) % 17) - 8);
                float rw = 22.0f + static_cast<float>((h >> 16) % 14);
                DrawEllipse(static_cast<int>(mx), static_cast<int>(my), rw, rw * 0.6f, kMudDark);
                DrawEllipse(static_cast<int>(mx), static_cast<int>(my), rw * 0.82f, rw * 0.45f, kMud);
                DrawEllipse(static_cast<int>(mx - rw * 0.25f), static_cast<int>(my - 3), rw * 0.2f, rw * 0.08f,
                            Color{150, 120, 80, 160});
            } else if (roll < 40) {
                DrawFernTuft({px + 12 + static_cast<float>((h >> 9) % 40), py + 20 + static_cast<float>((h >> 14) % 36)},
                             h);
            } else if (roll < 44) {
                // Little flowers.
                Color petal = (h >> 20) & 1 ? Color{240, 120, 160, 255} : Color{250, 220, 90, 255};
                for (int f = 0; f < 3; ++f) {
                    Vector2 c{px + 10 + static_cast<float>((h >> (f * 5)) % 44), py + 10 + static_cast<float>((h >> (f * 5 + 2)) % 44)};
                    DrawCircleV(c, 3.0f, petal);
                    DrawCircleV(c, 1.2f, Color{120, 70, 30, 255});
                }
            }
        }
    }

    // Pass 2: palms (taller, so they get their own pass and a wider margin).
    int px0 = static_cast<int>(std::floor((left - decoMargin) / ts));
    int px1 = static_cast<int>(std::ceil((right + decoMargin) / ts));
    int py0 = static_cast<int>(std::floor((top - decoMargin) / ts));
    int py1 = static_cast<int>(std::ceil((bottom + decoMargin) / ts));
    for (int ty = py0; ty < py1; ++ty) {
        for (int tx = px0; tx < px1; ++tx) {
            if (!inMap(tx, ty)) continue;
            unsigned int h = TileHash(tx * 3 + 11, ty * 5 - 7);
            if (h % 100 >= 4) continue;
            Vector2 base{tx * ts + ts * 0.5f, ty * ts + ts * 0.9f};
            float height = 70.0f + static_cast<float>((h >> 8) % 40);
            float lean = (static_cast<float>((h >> 4) % 21) - 10.0f) * 0.04f;
            DrawPalm(base, height, lean, h);
        }
    }

    // Dense undergrowth around the map edge.
    const float wall = 36.0f;
    DrawRectangleLinesEx({-ext - wall, -ext - wall, 2 * (ext + wall), 2 * (ext + wall)}, wall, kJungleEdge);
}

void DrawPlayer(const Player& player) {
    const bool hurt = player.hurtTimer > 0.0f;
    Color body = hurt ? Color{235, 80, 80, 255} : Color{70, 130, 220, 255};

    if (player.IsDashing()) {
        // Afterimages trailing behind the dash.
        for (int i = 1; i <= 3; ++i) {
            Vector2 ghost = Vector2Subtract(player.pos, Vector2Scale(player.dashDir, 14.0f * i));
            DrawCircleV(ghost, player.radius, Color{120, 220, 120, static_cast<unsigned char>(120 - i * 30)});
        }
    }
    if (player.IsInvulnerable() && !hurt) {
        // Blink while invincible.
        if (static_cast<int>(GetTime() * 20.0) % 2 == 0) body = Color{170, 235, 170, 255};
    }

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

namespace {

// Largest font size (up to `maxSize`) that fits `text` inside `width`.
int FitFontSize(const char* text, int maxSize, float width) {
    int fs = maxSize;
    while (fs > 8 && MeasureText(text, fs) > width) --fs;
    return fs;
}

void DrawRuledLines(Rectangle r, float spacing, Color color) {
    for (float ly = r.y + r.height * 0.3f; ly < r.y + r.height - 3; ly += spacing) {
        DrawLineV({r.x + 3, ly}, {r.x + r.width - 3, ly}, color);
    }
}

}  // namespace

void DrawEnemy(const Enemy& enemy, bool detentionMark) {
    const EnemyDef& def = GetEnemyDef(enemy.type);
    const float s = enemy.size;
    Rectangle rect{enemy.pos.x - s * 0.5f, enemy.pos.y - s * 0.5f, s, s};
    const Color outline{60, 60, 70, 255};
    const Color ruled{150, 180, 220, 255};
    const Color redInk{200, 40, 40, 255};

    Color fill = def.color;
    if (enemy.IsBurning()) fill = ColorLerp(fill, Color{255, 150, 80, 255}, 0.45f);
    if (enemy.hitFlash > 0.0f) fill = ColorLerp(fill, WHITE, 0.8f);  // white hit flash

    Color labelColor = redInk;
    float labelYOffset = 0.0f;

    switch (enemy.type) {
        case EnemyType::Worksheet:
            DrawRectangleRec(rect, fill);
            DrawRuledLines(rect, s * 0.22f, ruled);
            DrawRectangleLinesEx(rect, 2.0f, outline);
            break;

        case EnemyType::PopQuiz:
            // Sticky-note yellow with a big red question mark behind the label.
            DrawRectangleRec(rect, fill);
            DrawRectangleLinesEx(rect, 2.0f, Color{160, 120, 20, 255});
            labelColor = Color{170, 30, 30, 255};
            break;

        case EnemyType::Textbook: {
            DrawRectangleRec(rect, fill);
            // Spine on the left, page edges on the right.
            DrawRectangleRec({rect.x, rect.y, s * 0.18f, s}, Color{100, 35, 30, 255});
            DrawRectangleRec({rect.x + s - 6, rect.y + 3, 4, s - 6}, Color{240, 235, 215, 255});
            DrawRectangleLinesEx(rect, 2.5f, Color{50, 20, 20, 255});
            labelColor = Color{250, 220, 120, 255};
            break;
        }

        case EnemyType::Essay: {
            DrawRectangleRec(rect, fill);
            DrawRuledLines(rect, s * 0.12f, ruled);
            // Folded corner.
            Vector2 tr{rect.x + s, rect.y};
            DrawTriangle({tr.x - 10, tr.y}, {tr.x - 10, tr.y + 10}, {tr.x, tr.y + 10}, Color{190, 200, 220, 255});
            DrawRectangleLinesEx(rect, 2.0f, outline);
            labelYOffset = -s * 0.18f;
            break;
        }

        case EnemyType::Page:
            DrawRectangleRec(rect, fill);
            DrawRuledLines(rect, s * 0.3f, ruled);
            DrawRectangleLinesEx(rect, 1.5f, outline);
            labelColor = Color{120, 120, 140, 255};
            break;

        case EnemyType::GroupProject: {
            // Manila folder with a tab; pulsing gold outline marks it as elite.
            float pulse = 0.5f + 0.5f * sinf(static_cast<float>(GetTime()) * 5.0f);
            DrawRectangleRec({rect.x + 6, rect.y - 10, s * 0.4f, 12}, fill);
            DrawRectangleRec(rect, fill);
            DrawLineEx({rect.x, rect.y + s * 0.25f}, {rect.x + s, rect.y + s * 0.25f}, 2.0f, Color{190, 110, 40, 255});
            DrawRectangleLinesEx({rect.x - 4, rect.y - 4, s + 8, s + 8}, 3.0f,
                                 ColorAlpha(Color{255, 215, 60, 255}, 0.5f + 0.5f * pulse));
            DrawRectangleLinesEx(rect, 2.0f, Color{120, 60, 20, 255});
            labelColor = Color{80, 40, 10, 255};
            DrawTextCentered("ELITE", {enemy.pos.x, rect.y - 22}, 14, Color{255, 215, 60, 255});
            break;
        }

        case EnemyType::FinalExam: {
            // Giant test paper: red header band, ruled lines, a big red "F".
            DrawRectangleRec({rect.x + 8, rect.y + 8, s, s}, Color{0, 0, 0, 60});  // shadow
            DrawRectangleRec(rect, fill);
            DrawRectangleRec({rect.x, rect.y, s, s * 0.22f}, Color{190, 30, 40, 255});
            DrawRuledLines({rect.x, rect.y + s * 0.15f, s, s * 0.85f}, s * 0.08f, ruled);
            DrawCircleLinesV({rect.x + s * 0.78f, rect.y + s * 0.62f}, s * 0.14f, redInk);
            DrawTextCentered("F", {rect.x + s * 0.78f, rect.y + s * 0.62f}, static_cast<int>(s * 0.2f), redInk);
            DrawRectangleLinesEx(rect, 4.0f, Color{120, 20, 30, 255});
            labelColor = RAYWHITE;
            labelYOffset = -s * 0.39f;
            break;
        }

        case EnemyType::JungleOps: {
            // The Final Exam in field gear: camo header band, a big red "F", subtitle.
            DrawRectangleRec({rect.x + 8, rect.y + 8, s, s}, Color{0, 0, 0, 70});  // shadow
            DrawRectangleRec(rect, fill);
            Rectangle band{rect.x, rect.y, s, s * 0.22f};
            DrawRectangleRec(band, Color{78, 104, 54, 255});
            for (int i = 0; i < 9; ++i) {  // camo blotches
                float bx = band.x + 10 + i * (s - 20) / 8.0f;
                float by = band.y + band.height * (i % 2 ? 0.35f : 0.65f);
                DrawEllipse(static_cast<int>(bx), static_cast<int>(by), 11, 6,
                            (i % 3 == 0) ? Color{52, 72, 40, 255} : Color{120, 110, 70, 255});
            }
            DrawRuledLines({rect.x, rect.y + s * 0.15f, s, s * 0.85f}, s * 0.08f, ruled);
            DrawCircleLinesV({rect.x + s * 0.78f, rect.y + s * 0.62f}, s * 0.14f, redInk);
            DrawTextCentered("F", {rect.x + s * 0.78f, rect.y + s * 0.62f}, static_cast<int>(s * 0.2f), redInk);
            DrawTextCentered("JUNGLE OPS", {enemy.pos.x - s * 0.12f, rect.y + s * 0.45f}, static_cast<int>(s * 0.11f),
                             Color{60, 90, 40, 255});
            DrawRectangleLinesEx(rect, 4.0f, Color{50, 70, 30, 255});
            labelColor = RAYWHITE;
            labelYOffset = -s * 0.39f;
            break;
        }

        case EnemyType::Count:
            break;
    }

    if (enemy.bandana) {
        // Bandana tied across the top, with the knot's tails flapping on the right.
        Color cloth = enemy.IsBoss() ? Color{190, 40, 40, 255} : Color{200, 50, 50, 255};
        if (enemy.IsElite()) cloth = Color{70, 100, 60, 255};
        float bh = fmaxf(5.0f, s * 0.16f);
        float by = enemy.IsBoss() ? rect.y + s * 0.22f : rect.y + s * 0.08f;
        DrawRectangleRec({rect.x - 1, by, s + 2, bh}, cloth);
        for (int d = 0; d < 4; ++d) {  // dots on the cloth
            DrawCircleV({rect.x + s * (0.15f + d * 0.23f), by + bh * 0.5f}, fmaxf(1.0f, bh * 0.15f),
                        Color{250, 240, 230, 200});
        }
        float flap = sinf(static_cast<float>(GetTime()) * 9.0f + enemy.id) * 3.0f;
        Vector2 knot{rect.x + s + 1, by + bh * 0.5f};
        DrawTriangle(knot, {knot.x + bh * 1.6f, knot.y - bh * 0.6f + flap}, {knot.x + bh * 1.4f, knot.y + flap * 0.3f},
                     cloth);
        DrawTriangle(knot, {knot.x + bh * 1.3f, knot.y + flap * 0.5f}, {knot.x + bh * 1.5f, knot.y + bh * 0.8f + flap},
                     cloth);
        DrawTriangle(knot, {knot.x + bh * 1.4f, knot.y + flap * 0.3f}, {knot.x + bh * 1.6f, knot.y - bh * 0.6f + flap},
                     cloth);
        DrawTriangle(knot, {knot.x + bh * 1.5f, knot.y + bh * 0.8f + flap}, {knot.x + bh * 1.3f, knot.y + flap * 0.5f},
                     cloth);
    }

    if (enemy.slowTimer > 0.0f && !enemy.IsBoss()) {
        // Glue drips along the bottom edge.
        const Color glue{240, 235, 200, 200};
        DrawRectangleRec({rect.x, rect.y + s - 4, s, 4}, glue);
        DrawCircleV({rect.x + s * 0.25f, rect.y + s + 1}, 3.0f, glue);
        DrawCircleV({rect.x + s * 0.7f, rect.y + s + 2}, 2.5f, glue);
    }

    if (enemy.IsMarked()) {
        // Highlighter stripe across the middle.
        DrawRectangleRec({rect.x - 3, enemy.pos.y - s * 0.18f, s + 6, s * 0.36f}, Color{240, 250, 60, 120});
    }

    int fs = FitFontSize(def.label, static_cast<int>(s * 0.4f), s - 6);
    DrawTextCentered(def.label, {enemy.pos.x, enemy.pos.y + labelYOffset}, fs, labelColor);

    if (enemy.IsBurning()) {
        // Little flame licking the top edge.
        float flicker = sinf(static_cast<float>(GetTime()) * 25.0f + enemy.id) * 2.0f;
        Vector2 base{enemy.pos.x + s * 0.25f, rect.y + 2};
        DrawTriangle({base.x, base.y - 10 - flicker}, {base.x - 5, base.y}, {base.x + 5, base.y},
                     Color{250, 130, 40, 230});
        DrawTriangle({base.x, base.y - 5 - flicker}, {base.x - 2.5f, base.y}, {base.x + 2.5f, base.y},
                     Color{255, 230, 90, 255});
    }

    if (detentionMark && enemy.detentionSpawn) {
        // Purple "detention slip" corner: worth bonus XP.
        Vector2 c{rect.x + 2, rect.y + s - 2};
        DrawTriangle({c.x, c.y - 12}, c, {c.x + 12, c.y}, Color{200, 60, 200, 255});
    }

    // Small HP bar once damaged (the boss gets a big one in the HUD instead).
    if (!enemy.IsBoss() && enemy.hp < enemy.maxHp) {
        float frac = fmaxf(0.0f, enemy.hp / enemy.maxHp);
        Rectangle bar{rect.x, rect.y - 6, s, enemy.IsElite() ? 5.0f : 3.0f};
        DrawRectangleRec(bar, Color{60, 20, 20, 200});
        DrawRectangleRec({bar.x, bar.y, bar.width * frac, bar.height}, Color{230, 60, 60, 255});
    }
}

void DrawChest(Vector2 pos, float time) {
    float bob = sinf(time * 3.0f) * 3.0f;
    Rectangle body{pos.x - 18, pos.y - 10 + bob, 36, 24};
    // Glow so it is easy to spot.
    DrawCircleV({pos.x, pos.y + bob}, 34.0f + 4.0f * sinf(time * 5.0f), Color{255, 220, 80, 50});
    DrawRectangleRec(body, Color{150, 95, 45, 255});
    DrawRectangleRec({body.x, body.y - 8, body.width, 10}, Color{175, 115, 55, 255});  // lid
    DrawRectangleLinesEx({body.x, body.y - 8, body.width, body.height + 8}, 2.0f, Color{80, 45, 20, 255});
    DrawRectangleRec({pos.x - 4, body.y - 2, 8, 9}, GOLD);  // latch
    DrawStar({pos.x, body.y - 22}, 7.0f, 3.0f, time, GOLD);
    DrawTextCentered("FREE LV", {pos.x, body.y + body.height + 10}, 12, Color{120, 70, 20, 255});
}

void DrawEnemyBullet(const EnemyBullet& b) {
    // Crumpled paper ball with a red ink mark.
    DrawPoly(b.pos, 6, b.radius + 1.5f, b.spin * RAD2DEG, Color{120, 20, 30, 255});
    DrawPoly(b.pos, 6, b.radius, b.spin * RAD2DEG, Color{250, 245, 235, 255});
    Vector2 d = Vector2Scale(util::FromAngle(b.spin), b.radius * 0.5f);
    DrawLineEx(Vector2Subtract(b.pos, d), Vector2Add(b.pos, d), 2.0f, Color{200, 40, 40, 255});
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
        case ProjectileKind::PaperPlane: {
            // Folded paper triangle pointing along its velocity.
            Vector2 dir = util::SafeNormalize(p.vel);
            Vector2 side{-dir.y, dir.x};
            float r = p.radius * 1.4f;
            Vector2 nose = Vector2Add(p.pos, Vector2Scale(dir, r));
            Vector2 tail = Vector2Subtract(p.pos, Vector2Scale(dir, r * 0.8f));
            Vector2 left = Vector2Add(tail, Vector2Scale(side, r * 0.8f));
            Vector2 right = Vector2Subtract(tail, Vector2Scale(side, r * 0.8f));
            const Color paper{250, 250, 255, 255};
            const Color fold{150, 170, 210, 255};
            // raylib wants counter-clockwise winding; draw both to be safe.
            DrawTriangle(nose, left, right, paper);
            DrawTriangle(nose, right, left, paper);
            DrawLineEx(nose, left, 1.5f, fold);
            DrawLineEx(nose, right, 1.5f, fold);
            DrawLineEx(nose, tail, 1.5f, fold);
            break;
        }
        case ProjectileKind::Staple: {
            float angle = atan2f(p.vel.y, p.vel.x) * RAD2DEG;
            DrawRectanglePro({p.pos.x, p.pos.y, 10, 3}, {5, 1.5f}, angle, Color{200, 205, 215, 255});
            break;
        }
        case ProjectileKind::Lead: {
            // Thin graphite streak.
            Vector2 dir = util::SafeNormalize(p.vel);
            DrawLineEx(Vector2Subtract(p.pos, Vector2Scale(dir, 9)), Vector2Add(p.pos, Vector2Scale(dir, 4)), 3.0f,
                       Color{70, 70, 85, 255});
            DrawCircleV(Vector2Add(p.pos, Vector2Scale(dir, 4)), 1.8f, Color{255, 215, 60, 255});
            break;
        }
        case ProjectileKind::ScissorBlade:
            DrawScissorBlade(p.pos, atan2f(p.vel.y, p.vel.x) + PI * 0.5f, p.radius);
            break;
    }
}

void DrawStar(Vector2 center, float outerRadius, float innerRadius, float rotation, Color color) {
    Vector2 pts[10];
    for (int i = 0; i < 10; ++i) {
        float r = (i % 2 == 0) ? outerRadius : innerRadius;
        float a = rotation - PI * 0.5f + i * (PI / 5.0f);
        pts[i] = {center.x + cosf(a) * r, center.y + sinf(a) * r};
    }
    for (int i = 0; i < 10; ++i) {
        // Fan from the center, wound counter-clockwise for raylib.
        DrawTriangle(center, pts[(i + 1) % 10], pts[i], color);
    }
}

void DrawXpStar(Vector2 pos, int value, float time) {
    float size = 6.0f + fminf(static_cast<float>(value), 20.0f) * 0.5f;
    float bob = sinf(time * 4.0f + pos.x * 0.05f) * 1.5f;
    Vector2 c{pos.x, pos.y + bob};
    Color color = value >= 10 ? Color{255, 120, 220, 255} : (value >= 3 ? Color{120, 220, 255, 255} : GOLD);
    DrawStar(c, size + 1.5f, (size + 1.5f) * 0.45f, 0.0f, Color{120, 80, 10, 255});
    DrawStar(c, size, size * 0.45f, 0.0f, color);
}

void DrawDog(Vector2 pos, Vector2 facing, bool biting, DogStyle style) {
    Color fur{170, 115, 65, 255};
    Color dark{90, 55, 30, 255};
    float k = 1.0f;  // size scale
    const char* label = "DOG";
    if (style == DogStyle::Hellhound) {
        fur = Color{60, 40, 40, 255};
        dark = Color{230, 80, 30, 255};
        k = 1.2f;
        label = "HELLHOUND";
    } else if (style == DogStyle::FireTeam) {
        fur = Color{165, 120, 70, 255};
        dark = Color{75, 50, 30, 255};
        k = 1.35f;
        label = "DEVIL DOG";
    }
    Vector2 side{-facing.y, facing.x};
    const float facingDeg = atan2f(facing.y, facing.x) * RAD2DEG;

    if (style == DogStyle::FireTeam) {
        // Flamethrower: twin fuel tanks on the back, hose to a nozzle beside the head.
        const Color tank{95, 105, 80, 255};
        Vector2 back = Vector2Subtract(pos, Vector2Scale(facing, 5.0f * k));
        for (float s : {-1.0f, 1.0f}) {
            Vector2 t = Vector2Add(back, Vector2Scale(side, s * 4.5f * k));
            DrawRectanglePro({t.x, t.y, 15.0f * k, 6.0f * k}, {7.5f * k, 3.0f * k}, facingDeg, tank);
        }
        Vector2 gunBase = Vector2Add(pos, Vector2Scale(side, 9.0f * k));
        Vector2 gunTip = Vector2Add(gunBase, Vector2Scale(facing, 20.0f * k));
        DrawLineEx(back, gunBase, 2.0f * k, Color{40, 40, 40, 255});
        DrawLineEx(gunBase, gunTip, 3.5f * k, Color{70, 75, 70, 255});
        DrawCircleV(gunTip, 2.2f * k, biting ? Color{255, 170, 50, 255} : Color{60, 60, 60, 255});
    }

    // Tail, body, head.
    DrawLineEx(Vector2Subtract(pos, Vector2Scale(facing, 10 * k)), Vector2Subtract(pos, Vector2Scale(facing, 18 * k)),
               3.0f * k, dark);
    DrawCircleV(pos, 11.0f * k, fur);
    Vector2 head = Vector2Add(pos, Vector2Scale(facing, 11.0f * k));
    DrawCircleV(head, 8.0f * k, fur);
    DrawCircleV(Vector2Add(head, Vector2Scale(side, 6.0f * k)), 3.5f * k, dark);  // ear
    DrawCircleV(Vector2Subtract(head, Vector2Scale(side, 6.0f * k)), 3.5f * k, dark);
    DrawCircleV(Vector2Add(head, Vector2Scale(facing, 6.0f * k)), 2.5f * k, BLACK);  // nose
    if (style == DogStyle::Hellhound) {
        // Glowing eyes.
        Vector2 eye = Vector2Add(head, Vector2Scale(facing, 2.0f * k));
        DrawCircleV(Vector2Add(eye, Vector2Scale(side, 3.0f * k)), 1.6f * k, YELLOW);
        DrawCircleV(Vector2Subtract(eye, Vector2Scale(side, 3.0f * k)), 1.6f * k, YELLOW);
    }
    if (style == DogStyle::FireTeam) {
        // Military helmet: olive dome over the back of the head, darker brim and a chin strap.
        const Color helmet{85, 100, 60, 255};
        Vector2 dome = Vector2Subtract(head, Vector2Scale(facing, 1.5f * k));
        DrawCircleV(dome, 7.5f * k, helmet);
        DrawCircleV(Vector2Subtract(dome, Vector2Scale(facing, 1.5f * k)), 4.0f * k, Color{105, 122, 75, 255});
        Vector2 brim = Vector2Add(dome, Vector2Scale(facing, 5.5f * k));
        DrawLineEx(Vector2Add(brim, Vector2Scale(side, 7.0f * k)), Vector2Subtract(brim, Vector2Scale(side, 7.0f * k)),
                   2.5f * k, Color{55, 65, 40, 255});
        Vector2 eye = Vector2Add(head, Vector2Scale(facing, 4.0f * k));
        DrawCircleV(Vector2Add(eye, Vector2Scale(side, 3.0f * k)), 1.3f * k, BLACK);
        DrawCircleV(Vector2Subtract(eye, Vector2Scale(side, 3.0f * k)), 1.3f * k, BLACK);
    }
    if (biting && style == DogStyle::Normal) {
        DrawCircleLinesV(Vector2Add(head, Vector2Scale(facing, 10.0f)), 9.0f, WHITE);
    }
    DrawTextCentered(label, {pos.x, pos.y - 20 * k}, 10, dark);
}

void DrawFlameCone(Vector2 origin, Vector2 dir, float range, float halfAngle, float time) {
    float baseDeg = atan2f(dir.y, dir.x) * RAD2DEG;
    float halfDeg = halfAngle * RAD2DEG;
    float flicker = 1.0f + 0.08f * sinf(time * 30.0f);
    DrawCircleSector(origin, range * flicker, baseDeg - halfDeg, baseDeg + halfDeg, 16, Color{255, 110, 30, 90});
    DrawCircleSector(origin, range * 0.65f * flicker, baseDeg - halfDeg * 0.7f, baseDeg + halfDeg * 0.7f, 12,
                     Color{255, 200, 60, 120});
    // A few licking blobs along the cone.
    for (int i = 0; i < 5; ++i) {
        float t = fmodf(time * 3.0f + i * 0.2f, 1.0f);
        float a = (baseDeg + sinf(time * 13.0f + i * 2.1f) * halfDeg * 0.6f) * DEG2RAD;
        Vector2 p = Vector2Add(origin, Vector2Scale(util::FromAngle(a), range * t));
        DrawCircleV(p, 4.0f + 8.0f * t, Color{255, 150, 40, static_cast<unsigned char>(200 * (1.0f - t))});
    }
}

void DrawFirePatch(Vector2 pos, float radius, float lifeFrac) {
    unsigned char a = static_cast<unsigned char>(70 * lifeFrac);
    DrawCircleV(pos, radius * (0.6f + 0.4f * lifeFrac), Color{255, 100, 20, a});
    DrawCircleV(pos, radius * 0.45f * lifeFrac, Color{255, 200, 70, a});
}

void DrawJet(Vector2 pos, Vector2 dir, float scale) {
    Vector2 side{-dir.y, dir.x};
    float r = 18.0f * scale;
    Vector2 nose = Vector2Add(pos, Vector2Scale(dir, r));
    Vector2 tail = Vector2Subtract(pos, Vector2Scale(dir, r * 0.7f));
    Vector2 wingL = Vector2Add(Vector2Subtract(pos, Vector2Scale(dir, r * 0.3f)), Vector2Scale(side, r * 0.95f));
    Vector2 wingR = Vector2Subtract(Vector2Subtract(pos, Vector2Scale(dir, r * 0.3f)), Vector2Scale(side, r * 0.95f));
    const Color body{110, 160, 240, 255};
    const Color edge{30, 50, 100, 255};
    // Shadow, then the paper jet (both windings for raylib).
    Vector2 sh{8.0f * scale, 10.0f * scale};
    DrawTriangle(Vector2Add(nose, sh), Vector2Add(wingL, sh), Vector2Add(wingR, sh), Color{0, 0, 0, 50});
    DrawTriangle(Vector2Add(nose, sh), Vector2Add(wingR, sh), Vector2Add(wingL, sh), Color{0, 0, 0, 50});
    DrawTriangle(nose, wingL, wingR, body);
    DrawTriangle(nose, wingR, wingL, body);
    DrawLineEx(nose, tail, 2.0f, edge);
    DrawLineEx(nose, wingL, 1.5f, edge);
    DrawLineEx(nose, wingR, 1.5f, edge);
    // Afterburner.
    DrawCircleV(Vector2Subtract(tail, Vector2Scale(dir, 3.0f * scale)), 3.5f * scale, Color{255, 170, 60, 220});
}

void DrawHelicopter(Vector2 pos, Vector2 dir, float rotor, float scale) {
    Vector2 side{-dir.y, dir.x};
    const float k = scale;
    const float deg = atan2f(dir.y, dir.x) * RAD2DEG;
    const Color body{95, 115, 70, 255};
    const Color dark{45, 55, 35, 255};
    // Shadow on the ground.
    Vector2 sh{14.0f * k, 18.0f * k};
    DrawEllipse(static_cast<int>(pos.x + sh.x), static_cast<int>(pos.y + sh.y), 22.0f * k, 12.0f * k,
                Color{0, 0, 0, 55});
    // Skids.
    for (float s : {-1.0f, 1.0f}) {
        Vector2 c = Vector2Add(pos, Vector2Scale(side, s * 11.0f * k));
        DrawLineEx(Vector2Subtract(c, Vector2Scale(dir, 14.0f * k)), Vector2Add(c, Vector2Scale(dir, 14.0f * k)),
                   2.0f * k, dark);
    }
    // Tail boom and tail rotor.
    Vector2 tail = Vector2Subtract(pos, Vector2Scale(dir, 34.0f * k));
    DrawLineEx(pos, tail, 5.0f * k, body);
    Vector2 fin = Vector2Add(tail, Vector2Scale(side, 6.0f * k * sinf(rotor * 3.0f)));
    DrawLineEx(Vector2Subtract(tail, Vector2Subtract(fin, tail)), fin, 2.0f * k, dark);
    // Fuselage and cockpit bubble.
    DrawRectanglePro({pos.x, pos.y, 34.0f * k, 18.0f * k}, {17.0f * k, 9.0f * k}, deg, body);
    DrawCircleV(Vector2Add(pos, Vector2Scale(dir, 15.0f * k)), 9.0f * k, body);
    DrawCircleV(Vector2Add(pos, Vector2Scale(dir, 17.0f * k)), 6.0f * k, Color{150, 210, 230, 255});
    // Main rotor: two long blades spinning, plus a faint disc.
    DrawCircleV(pos, 34.0f * k, Color{200, 200, 200, 35});
    for (int i = 0; i < 2; ++i) {
        Vector2 b = Vector2Scale(util::FromAngle(rotor + i * PI * 0.5f), 34.0f * k);
        DrawLineEx(Vector2Subtract(pos, b), Vector2Add(pos, b), 3.0f * k, Color{35, 35, 35, 230});
    }
    DrawCircleV(pos, 3.5f * k, dark);
}

void DrawRerollPickup(Vector2 pos, float time) {
    // A spinning die with circling arrows, so it reads as "re-roll".
    float bob = sinf(time * 3.0f + pos.y * 0.03f) * 2.0f;
    Vector2 c{pos.x, pos.y + bob};
    float pulse = 0.5f + 0.5f * sinf(time * 5.0f);
    DrawCircleV(c, 20.0f, Color{90, 220, 230, static_cast<unsigned char>(40 + 50 * pulse)});
    DrawRectanglePro({c.x, c.y, 18, 18}, {9, 9}, time * 90.0f, Color{240, 245, 250, 255});
    DrawCircleV(c, 2.5f, Color{30, 40, 60, 255});
    for (int i = 0; i < 2; ++i) {
        float a0 = time * 2.5f * RAD2DEG + i * 180.0f;
        DrawRing(c, 14.0f, 16.5f, a0, a0 + 120.0f, 10, Color{90, 220, 230, 255});
    }
    DrawTextCentered("RE-ROLL", {c.x, c.y - 26}, 10, Color{90, 220, 230, 255});
}

void DrawMagnetPickup(Vector2 pos, float time) {
    // Red horseshoe magnet with silver tips and a pulsing glow.
    float bob = sinf(time * 3.0f + pos.x * 0.03f) * 2.0f;
    Vector2 c{pos.x, pos.y + bob};
    float pulse = 0.5f + 0.5f * sinf(time * 6.0f);
    DrawCircleV(c, 20.0f, Color{255, 80, 80, static_cast<unsigned char>(40 + 50 * pulse)});
    const Color red{220, 40, 50, 255};
    DrawRing({c.x, c.y + 2}, 6.0f, 12.0f, 0.0f, 180.0f, 16, red);  // the U bend (bottom half)
    DrawRectangleRec({c.x - 12, c.y - 10, 6, 12}, red);
    DrawRectangleRec({c.x + 6, c.y - 10, 6, 12}, red);
    DrawRectangleRec({c.x - 12, c.y - 14, 6, 5}, Color{225, 230, 240, 255});
    DrawRectangleRec({c.x + 6, c.y - 14, 6, 5}, Color{225, 230, 240, 255});
    DrawTextCentered("MAGNET", {c.x, c.y - 26}, 10, Color{255, 120, 120, 255});
}

void DrawMagnetField(Vector2 center, float frac, float time) {
    // Rings sliding inward toward the player.
    for (int i = 0; i < 3; ++i) {
        float phase = fmodf(time * 0.9f + i / 3.0f, 1.0f);
        float r = 40.0f + (1.0f - phase) * 260.0f;
        unsigned char a = static_cast<unsigned char>(110 * phase * fminf(1.0f, frac * 3.0f));
        DrawRing(center, r - 3.0f, r, 0.0f, 360.0f, 48, Color{255, 90, 90, a});
    }
}

void DrawGluePuddle(Vector2 pos, float radius, float lifeFrac) {
    float fade = fminf(1.0f, lifeFrac * 4.0f);  // fades out over its last quarter
    unsigned char a = static_cast<unsigned char>(170 * fade);
    DrawCircleV(pos, radius, Color{235, 228, 185, a});
    DrawCircleV({pos.x - radius * 0.3f, pos.y - radius * 0.25f}, radius * 0.35f,
                Color{255, 252, 235, static_cast<unsigned char>(a * 0.7f)});
    DrawCircleLinesV(pos, radius, Color{190, 175, 120, a});
    DrawCircleV({pos.x + radius * 0.45f, pos.y + radius * 0.2f}, radius * 0.18f, Color{235, 228, 185, a});
}

void DrawHighlightStroke(Vector2 from, Vector2 to, float lifeFrac) {
    unsigned char a = static_cast<unsigned char>(200 * lifeFrac);
    DrawLineEx(from, to, 9.0f, Color{240, 250, 60, static_cast<unsigned char>(a * 0.5f)});
    DrawLineEx(from, to, 3.0f, Color{250, 255, 150, a});
}

void DrawBomb(Vector2 pos, float fuseFrac) {
    // A pencil falling point-first: shadow grows as it nears the ground.
    float shadow = 4.0f + 10.0f * (1.0f - fuseFrac);
    DrawEllipse(static_cast<int>(pos.x), static_cast<int>(pos.y), shadow, shadow * 0.5f, Color{0, 0, 0, 70});
    float lift = 40.0f * fuseFrac;
    Vector2 p{pos.x, pos.y - lift};
    DrawRectanglePro({p.x, p.y, 6, 20}, {3, 20}, 0.0f, Color{250, 200, 40, 255});
    DrawTriangle({p.x - 3, p.y}, {p.x, p.y + 6}, {p.x + 3, p.y}, Color{60, 50, 40, 255});
    DrawCircleV({p.x, p.y - 20}, 3.0f, Color{240, 140, 160, 255});
}

void DrawSliceSegment(Vector2 a, Vector2 b, float lifeFrac, float width) {
    unsigned char alpha = static_cast<unsigned char>(200 * lifeFrac);
    DrawLineEx(a, b, width * 0.9f, Color{240, 80, 120, static_cast<unsigned char>(alpha * 0.35f)});
    DrawLineEx(a, b, 3.0f, Color{230, 235, 245, alpha});
}

void DrawEffect(const VisualEffect& fx) {
    float t = fx.Progress();
    switch (fx.kind) {
        case EffectKind::Explosion: {
            float r = fx.radius * (0.4f + 0.6f * t);
            unsigned char a = static_cast<unsigned char>(220 * (1.0f - t));
            DrawCircleV(fx.pos, r, Color{255, 110, 30, static_cast<unsigned char>(a * 0.7f)});
            DrawCircleV(fx.pos, r * 0.6f, Color{255, 220, 90, a});
            DrawCircleLinesV(fx.pos, r, Color{120, 40, 20, a});
            break;
        }
        case EffectKind::Shockwave: {
            float r = fx.radius * t;
            unsigned char a = static_cast<unsigned char>(230 * (1.0f - t));
            DrawRing(fx.pos, fmaxf(0.0f, r - 18.0f), r, 0.0f, 360.0f, 64, Color{255, 90, 200, a});
            DrawRing(fx.pos, fmaxf(0.0f, r - 40.0f), fmaxf(0.0f, r - 18.0f), 0.0f, 360.0f, 64,
                     Color{255, 255, 255, static_cast<unsigned char>(a * 0.4f)});
            break;
        }
    }
}

void DrawFlameAura(Vector2 center, float radius, float time) {
    float pulse = 1.0f + sinf(time * 6.0f) * 0.03f;
    float r = radius * pulse;
    DrawCircleV(center, r, Color{255, 120, 30, 40});
    DrawCircleV(center, r * 0.7f, Color{255, 180, 60, 30});
    DrawCircleLinesV(center, r, Color{255, 120, 30, 150});
    // Flickering flame tongues around the rim.
    const int tongues = 14;
    for (int i = 0; i < tongues; ++i) {
        float a = time * 1.5f + i * (2.0f * PI / tongues);
        float h = 8.0f + 5.0f * sinf(time * 9.0f + i * 1.7f);
        Vector2 dir = util::FromAngle(a);
        Vector2 base = Vector2Add(center, Vector2Scale(dir, r - 4.0f));
        DrawCircleV(base, h * 0.5f, Color{255, 140, 40, 120});
        DrawCircleV(Vector2Add(base, Vector2Scale(dir, h * 0.4f)), h * 0.3f, Color{255, 220, 90, 140});
    }
}

void DrawRulerSwing(Vector2 center, Vector2 dir, float range, float arc, float progress) {
    float baseDeg = atan2f(dir.y, dir.x) * RAD2DEG;
    float halfDeg = arc * 0.5f * RAD2DEG;
    unsigned char alpha = static_cast<unsigned char>(160 * (1.0f - progress));
    DrawCircleSector(center, range, baseDeg - halfDeg, baseDeg + halfDeg, 24, Color{120, 200, 140, alpha});

    // The ruler itself sweeping across the arc.
    float a = (baseDeg - halfDeg + progress * 2.0f * halfDeg) * DEG2RAD;
    Vector2 rdir = util::FromAngle(a);
    Vector2 start = Vector2Add(center, Vector2Scale(rdir, 14.0f));
    float len = range - 14.0f;
    DrawRectanglePro({start.x, start.y, len, 12}, {0, 6}, a * RAD2DEG, Color{240, 220, 120, 255});
    for (int t = 1; t < 8; ++t) {
        Vector2 tick = Vector2Add(start, Vector2Scale(rdir, len * t / 8.0f));
        DrawCircleV(tick, 1.5f, Color{90, 70, 40, 255});
    }
}

void DrawScissorBlade(Vector2 pos, float angle, float radius) {
    float deg = angle * RAD2DEG;
    const Color steel{210, 215, 225, 255};
    // Two crossed blades and a handle ring.
    DrawRectanglePro({pos.x, pos.y, radius * 2.2f, radius * 0.45f}, {radius * 1.1f, radius * 0.225f}, deg + 20.0f,
                     steel);
    DrawRectanglePro({pos.x, pos.y, radius * 2.2f, radius * 0.45f}, {radius * 1.1f, radius * 0.225f}, deg - 20.0f,
                     steel);
    DrawCircleLinesV(pos, radius * 0.4f, Color{220, 90, 110, 255});
    DrawCircleV(pos, 2.0f, Color{60, 60, 70, 255});
}

void DrawDamageNumber(const DamageNumber& number) {
    const float life = number.time / DamageNumber::kDuration;
    const float alpha = life < 0.6f ? 1.0f : 1.0f - (life - 0.6f) / 0.4f;
    const bool big = number.amount >= 40.0f;
    // Pop in slightly larger, then settle. Crits are bigger still.
    int fontSize = (big ? 24 : 18) + (life < 0.15f ? 4 : 0) + (number.crit ? 6 : 0);
    char buf[16];
    if (number.amount < 1.0f) std::snprintf(buf, sizeof(buf), "%.1f", number.amount);
    else std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(number.amount + 0.5f));
    Color color = big ? Color{255, 210, 70, 255} : Color{255, 255, 255, 255};
    if (number.crit) {
        color = Color{255, 130, 40, 255};
        std::snprintf(buf, sizeof(buf), "%d!", static_cast<int>(number.amount + 0.5f));
    }
    Vector2 p = number.pos;
    DrawTextCentered(buf, {p.x + 1.5f, p.y + 1.5f}, fontSize, ColorAlpha(Color{20, 15, 25, 255}, alpha * 0.8f));
    DrawTextCentered(buf, p, fontSize, ColorAlpha(color, alpha));
}

}  // namespace render
