#include "platform/Art.hpp"

#include "core/MathUtil.hpp"
#include "core/Rng.hpp"
#include "platform/Gfx.hpp"

#include <rlgl.h>

#include <cmath>
#include <cstring>
#include <vector>

namespace alba {

using namespace gfx;

namespace {

// ---- Value noise: smooth pseudo-random hills, the basis of "natural" texture.
float valueNoise(float x, float y, int seed) {
    const int xi = static_cast<int>(std::floor(x));
    const int yi = static_cast<int>(std::floor(y));
    const float fx = x - static_cast<float>(xi);
    const float fy = y - static_cast<float>(yi);
    const float u = fx * fx * (3 - 2 * fx);
    const float v = fy * fy * (3 - 2 * fy);
    const float a = hash01(xi, yi, seed);
    const float b = hash01(xi + 1, yi, seed);
    const float c = hash01(xi, yi + 1, seed);
    const float d = hash01(xi + 1, yi + 1, seed);
    return lerpf(lerpf(a, b, u), lerpf(c, d, u), v);
}
/// Fractal (layered) noise: big shapes + smaller detail.
float fbm(float x, float y, int seed, int octaves = 4) {
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += amp * valueNoise(x * freq, y * freq, seed + o * 17);
        amp *= 0.5f;
        freq *= 2.0f;
    }
    return sum;
}
/// Same, but tileable horizontally with period `px` (for scrolling layers).
float fbmTileX(float x, float y, float period, int seed) {
    const float t = x / period;
    return lerpf(fbm(x, y, seed), fbm(x - period, y, seed), t);
}

/// An image we write directly, pixel by pixel.
struct Canvas {
    int w, h;
    std::vector<Color> px;
    Canvas(int width, int height, Color fill = BLANK)
        : w(width), h(height), px(static_cast<std::size_t>(width * height), fill) {}
    Color& at(int x, int y) { return px[static_cast<std::size_t>(y * w + x)]; }
    void blend(int x, int y, Color c) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        Color& d = at(x, y);
        const float a = c.a / 255.0f;
        d.r = static_cast<unsigned char>(d.r + (c.r - d.r) * a);
        d.g = static_cast<unsigned char>(d.g + (c.g - d.g) * a);
        d.b = static_cast<unsigned char>(d.b + (c.b - d.b) * a);
        d.a = static_cast<unsigned char>(std::min(255.0f, d.a + c.a * (1.0f - d.a / 255.0f)));
    }
    void disc(float cx, float cy, float r, Color c) {
        for (int y = static_cast<int>(cy - r - 1); y <= static_cast<int>(cy + r + 1); ++y)
            for (int x = static_cast<int>(cx - r - 1); x <= static_cast<int>(cx + r + 1); ++x) {
                const float d = std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) +
                                          (y + 0.5f - cy) * (y + 0.5f - cy));
                const float cover = clampv(r - d + 0.5f, 0.0f, 1.0f); // soft (anti-aliased) edge
                if (cover > 0) blend(x, y, fade(c, cover));
            }
    }
    rl::Texture upload(bool repeat, bool mipmaps = false) const {
        Image img{};
        img.width = w;
        img.height = h;
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        img.data = const_cast<Color*>(px.data()); // LoadTextureFromImage copies to the GPU
        rl::Texture t(LoadTextureFromImage(img));
        // OpenGL ES 2 (Android) only allows mipmaps and REPEAT on power-of-two
        // textures; anything else would render black on the phone.
        const bool pot = (w & (w - 1)) == 0 && (h & (h - 1)) == 0;
        if (mipmaps && pot) GenTextureMipmaps(&t.get());
        SetTextureFilter(t.get(),
                         t.get().mipmaps > 1 ? TEXTURE_FILTER_TRILINEAR : TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(t.get(), repeat && pot ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
        return t;
    }
};

/// A root that hangs and wanders downwards, drawn as a chain of shrinking discs.
void drawRootInto(Canvas& c, float x, float y, float length, float thick, Color col, Rng& rng) {
    float angle = kPi * 0.5f + rng.range(-0.3f, 0.3f);
    for (float d = 0; d < length; d += 1.5f) {
        const float t = d / length;
        c.disc(x, y, thick * (1.0f - t * 0.85f), col);
        angle += rng.range(-0.08f, 0.08f);
        angle = clampv(angle, kPi * 0.25f, kPi * 0.75f);
        x += std::cos(angle) * 1.5f;
        y += std::sin(angle) * 1.5f;
        if (rng.chance(0.012f) && t < 0.7f) // a little side rootlet
            drawRootInto(c, x, y, length * (1 - t) * 0.45f, thick * 0.5f, col, rng);
    }
}

} // namespace

Friend friendFromName(const char* name) {
    if (std::strcmp(name, "Mukisa") == 0) return Friend::Mukisa;
    if (std::strcmp(name, "Apio") == 0) return Friend::Apio;
    if (std::strcmp(name, "Wanjala") == 0) return Friend::Wanjala;
    return Friend::Nakato;
}

const Texture2D& Art::kitenge(int pattern, int palette) const {
    return kitenge_[static_cast<std::size_t>((pattern % 3) * 5 + (palette % 5))].get();
}

void Art::build() {
    // ---- 1. Kitenge / barkcloth patterns (3 motifs x 5 colourways), tileable 64x64.
    for (int pattern = 0; pattern < 3; ++pattern)
        for (int palette = 0; palette < 5; ++palette) {
            const auto& p = pal::kKitenge[palette];
            Canvas c(64, 64, p[0]);
            for (int y = 0; y < 64; ++y)
                for (int x = 0; x < 64; ++x) {
                    const float fx = static_cast<float>(x) + 0.5f;
                    const float fy = static_cast<float>(y) + 0.5f;
                    Color col = p[0];
                    if (pattern == 0) { // zig-zag chevrons
                        const float tri =
                            std::fabs(std::fmod(fx, 16.0f) - 8.0f); // 0..8 triangle wave
                        const float band = std::fmod(fy + tri * 1.2f, 16.0f);
                        if (band < 5)
                            col = p[1];
                        else if (band < 7)
                            col = p[2];
                        else if (band > 12 && band < 13.5f)
                            col = p[3];
                    } else if (pattern == 1) { // diamonds
                        const float cx = std::fmod(fx, 32.0f) - 16.0f;
                        const float cy = std::fmod(fy, 32.0f) - 16.0f;
                        const float d = std::fabs(cx) + std::fabs(cy);
                        if (d < 4)
                            col = p[3];
                        else if (d < 9)
                            col = p[2];
                        else if (d < 14)
                            col = p[1];
                        else if (d > 15.0f && d < 16.5f)
                            col = p[3];
                    } else { // concentric circles (like a woven basket lid)
                        const float cx = std::fmod(fx, 32.0f) - 16.0f;
                        const float cy = std::fmod(fy, 32.0f) - 16.0f;
                        const float d = std::sqrt(cx * cx + cy * cy);
                        if (d < 3)
                            col = p[3];
                        else if (d < 15) {
                            const int ring = static_cast<int>(d / 3.0f);
                            col = (ring % 2) ? p[1] : p[2];
                        }
                    }
                    // A little cloth grain so it does not look like flat vector art.
                    const float grain = 0.9f + 0.1f * hash01(x, y, pattern * 31 + palette);
                    c.at(x, y) = {static_cast<unsigned char>(col.r * grain),
                                  static_cast<unsigned char>(col.g * grain),
                                  static_cast<unsigned char>(col.b * grain), 255};
                }
            kitenge_[static_cast<std::size_t>(pattern * 5 + palette)] = c.upload(true);
        }

    // ---- 2. Soft radial light (white centre fading to transparent).
    {
        Canvas c(128, 128);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) {
                const float dx = (static_cast<float>(x) + 0.5f - 64.0f) / 64.0f;
                const float dy = (static_cast<float>(y) + 0.5f - 64.0f) / 64.0f;
                const float d = clampv(std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);
                const float a = (1.0f - d) * (1.0f - d);
                c.at(x, y) = {255, 255, 255, static_cast<unsigned char>(a * 255)};
            }
        light_ = c.upload(false);
    }

    // ---- 3. Vignette: darkens the corners to focus the eye on the middle.
    {
        Canvas c(320, 180);
        for (int y = 0; y < 180; ++y)
            for (int x = 0; x < 320; ++x) {
                const float dx = (static_cast<float>(x) / 319.0f - 0.5f) * 2.0f;
                const float dy = (static_cast<float>(y) / 179.0f - 0.5f) * 2.0f;
                const float d = std::sqrt(dx * dx * 0.8f + dy * dy * 1.1f);
                const float a = smoothstep(0.6f, 1.45f, d) * 0.62f;
                c.at(x, y) = {pal::kNight.r, pal::kNight.g, pal::kNight.b,
                              static_cast<unsigned char>(a * 255)};
            }
        vignette_ = c.upload(false);
    }

    // ---- 4. Far burrow wall: layered murram strata, pebbles and warm glowing
    //         tunnel openings in the distance. Tileable horizontally (1024 px).
    {
        constexpr int W = 1024;
        constexpr int H = 720;
        Canvas c(W, H);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const float fx = static_cast<float>(x);
                const float fy = static_cast<float>(y);
                const float n = fbmTileX(fx / 110.0f, fy / 110.0f, W / 110.0f, 3);
                const float strata = 0.5f + 0.5f * std::sin(fy / 26.0f + n * 5.0f);
                const float depth = fy / H; // deeper = darker
                Color base = mix(rgb(0x4A2016), rgb(0x24100B), depth * 0.9f);
                base = mix(base, rgb(0x5A2A1C), strata * 0.35f);
                const float grain = 0.88f + 0.12f * hash01(x, y, 5);
                c.at(x, y) = {static_cast<unsigned char>(base.r * grain),
                              static_cast<unsigned char>(base.g * grain),
                              static_cast<unsigned char>(base.b * grain), 255};
            }
        Rng rng(77);
        for (int i = 0; i < 260; ++i) { // pebbles and laterite nodules
            const float x = rng.range(0, W);
            const float y = rng.range(0, H);
            const float r = rng.range(1.5f, 5.0f);
            const Color pc = rng.chance(0.5f) ? rgb(0x6A3A26) : rgb(0x2A120B);
            c.disc(x, y, r, fade(pc, 0.5f));
            if (x < 8) c.disc(x + W, y, r, fade(pc, 0.5f));
            if (x > W - 8) c.disc(x - W, y, r, fade(pc, 0.5f));
        }
        for (int i = 0; i < 2; ++i) { // two distant tunnel openings, faintly lit by dawn
            const float x = 260.0f + static_cast<float>(i) * 512.0f + rng.range(-40, 40);
            const float y = rng.range(200, 420);
            const float r = rng.range(22, 34);
            for (float g = r * 2.2f; g > r; g -= 2.0f)
                c.disc(x, y, g, fade(pal::kDawn, 0.010f));
            c.disc(x, y, r, rgb(0x1C0C09));
            c.disc(x - r * 0.15f, y - r * 0.1f, r * 0.7f, fade(pal::kDawn, 0.10f));
        }
        farWall_ = c.upload(true, true);
    }

    // ---- 5. Middle layer: hanging roots (transparent background), tileable 1280 px.
    {
        constexpr int W = 1280;
        constexpr int H = 720;
        Canvas c(W, H);
        Rng rng(1234);
        for (int i = 0; i < 26; ++i) {
            const float x = rng.range(20, W - 20);
            drawRootInto(c, x, -4, rng.range(80, 300), rng.range(3, 7), fade(rgb(0x2E140C), 0.75f),
                         rng);
        }
        for (int i = 0; i < 10; ++i) { // roots reaching up from below
            Rng r2(900 + static_cast<std::uint32_t>(i));
            const float x = rng.range(20, W - 20);
            float y = H + 4.0f;
            float px = x;
            const float len = rng.range(60, 160);
            for (float d = 0; d < len; d += 1.5f) {
                c.disc(px, y, 4.0f * (1 - d / len), fade(rgb(0x2E140C), 0.6f));
                y -= 1.5f;
                px += r2.range(-1.0f, 1.0f);
            }
        }
        midLayer_ = c.upload(true, true);
    }

    // ---- 6. Soil detail: grain + clumps, multiplied over the murram tiles.
    {
        Canvas c(256, 256);
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x) {
                const float n =
                    fbm(static_cast<float>(x) / 32.0f, static_cast<float>(y) / 32.0f, 9);
                const float tile = lerpf(
                    n, fbm((static_cast<float>(x) - 256) / 32.0f, static_cast<float>(y) / 32.0f, 9),
                    static_cast<float>(x) / 256.0f);
                const float g = 0.78f + 0.3f * tile + 0.08f * hash01(x, y, 3);
                const auto v = static_cast<unsigned char>(clampv(g, 0.0f, 1.0f) * 255);
                c.at(x, y) = {v, v, v, 255};
            }
        soilNoise_ = c.upload(true);
    }
}

// =============================================================================
//  Characters
// =============================================================================
void Art::drawCritter(Vec2 foot, const CritterPose& pose, Color skin, Color shade, float time) {
    const Color line = pal::kKatoLine;
    rlPushMatrix();
    rlTranslatef(foot.x, foot.y, 0);
    rlRotatef(pose.lean * RAD2DEG, 0, 0, 1);
    rlScalef(pose.facing * pose.squashX, pose.squashY, 1);

    const float run = pose.runAmount;
    const float bob = pose.airborne ? 0.0f : -std::fabs(std::sin(pose.runPhase)) * 3.0f * run;
    const float breathe = std::sin(time * 2.4f) * 0.8f * (1.0f - run);
    const float stepA = std::sin(pose.runPhase) * 7.0f * run;
    const float liftA = std::max(0.0f, std::cos(pose.runPhase)) * 4.0f * run;
    const float liftB = std::max(0.0f, -std::cos(pose.runPhase)) * 4.0f * run;

    // Tail
    DrawSplineSegmentBezierQuadratic({-24, -12 + bob}, {-34, -14 + bob}, {-38, -6 + bob}, 3.0f,
                                     shade);
    // Back feet (behind the body)
    ellipse({-12 - stepA, -3 - liftB}, 8, 4.5f, line);
    ellipse({-12 - stepA, -3.5f - liftB}, 6.5f, 3.2f, shade);

    // Outline pass: slightly bigger shapes in the line colour, drawn first.
    const Vec2 body{-2, -21 + bob + breathe};
    const Vec2 head{17, -29 + bob};
    const Vec2 snout{28, -24.5f + bob};
    ellipse(body, 27, 19.5f + breathe * 0.4f, line);
    DrawCircleV(rv(head), 16.5f, line);
    ellipse(snout, 10.5f, 9.0f, line);
    // Fill pass
    ellipse(body, 24.5f, 17.0f + breathe * 0.4f, skin);
    DrawCircleV(rv(head), 14.0f, skin);
    ellipse(snout, 8.5f, 7.2f, skin);
    // Soft belly light and back shading = roundness
    ellipse({body.x + 2, body.y + 6}, 18, 8, mix(skin, WHITE, 0.25f));
    ellipse({body.x - 6, body.y - 7}, 14, 6, fade(shade, 0.6f));
    // Naked-mole-rat wrinkles
    for (int i = 0; i < 3; ++i) {
        const float x = -14.0f + static_cast<float>(i) * 8.0f;
        DrawSplineSegmentBezierQuadratic({x, body.y - 10}, {x + 3, body.y - 4}, {x, body.y + 2},
                                         1.4f, fade(shade, 0.9f));
    }
    // Ear, blush, nose
    DrawCircleV({head.x - 8, head.y - 6}, 3.6f, shade);
    ellipse({head.x + 4, head.y + 5}, 4.5f, 2.6f, fade(pal::kDawnPink, 0.55f));
    DrawCircleV({snout.x + 6.5f, snout.y - 2.5f}, 2.4f, rgb(0xC9566A));
    // Eye (small, like a real mole rat), with a blink
    const float eyeH = 2.8f * (1.0f - pose.blink * 0.9f);
    ellipse({head.x + 2.5f, head.y - 4.0f}, 2.6f, eyeH, pal::kNight);
    if (pose.blink < 0.5f) DrawCircleV({head.x + 3.3f, head.y - 4.8f}, 0.9f, WHITE);
    // The famous buck teeth
    DrawRectangleRounded({snout.x - 1.0f, snout.y + 4.5f, 3.6f, 8.0f}, 0.5f, 4, pal::kTooth);
    DrawRectangleRounded({snout.x + 2.9f, snout.y + 4.5f, 3.6f, 8.0f}, 0.5f, 4,
                         mix(pal::kTooth, shade, 0.15f));
    // Whiskers
    DrawLineEx({snout.x + 4, snout.y}, {snout.x + 14, snout.y - 3}, 1.0f, fade(line, 0.6f));
    DrawLineEx({snout.x + 4, snout.y + 2}, {snout.x + 14, snout.y + 3}, 1.0f, fade(line, 0.6f));

    // Front feet
    ellipse({11 + stepA, -3 - liftA}, 8, 4.5f, line);
    ellipse({11 + stepA, -3.5f - liftA}, 6.5f, 3.2f, mix(skin, shade, 0.4f));

    // Arm (+ brush for Kato), reaching out when hugging
    const float hug = pose.hug;
    const Vec2 shoulder{8, -18 + bob};
    const Vec2 hand{shoulder.x + 10 + hug * 8,
                    shoulder.y + 6 - hug * 14 + std::sin(time * 3) * 0.8f};
    DrawLineEx(rv(shoulder), rv(hand), 6.0f, line);
    DrawLineEx(rv(shoulder), rv(hand), 4.0f, mix(skin, shade, 0.3f));
    if (pose.brush.a > 0 && hug < 0.5f) {
        const Vec2 tip{hand.x + 12, hand.y - 20};
        DrawLineEx({hand.x - 3, hand.y + 4}, rv(tip), 3.2f, rgb(0x7A4A24)); // wooden ekkalaamu
        DrawCircleV({tip.x + 1, tip.y - 2}, 4.6f, pal::kInk);
        DrawCircleV({tip.x + 1, tip.y - 2}, 3.6f, pose.brush);
        DrawCircleV({tip.x, tip.y - 3}, 1.2f, fade(WHITE, 0.6f));
    }
    DrawCircleV(rv(hand), 3.4f, skin);
    rlPopMatrix();
}

void Art::drawKato(Vec2 foot, const CritterPose& pose, float time) {
    drawCritter(foot, pose, pal::kKatoSkin, pal::kKatoShade, time);
}

void Art::drawFriend(Vec2 foot, Friend who, const CritterPose& pose, float time) {
    Color skin = pal::kKatoSkin;
    Color shade = pal::kKatoShade;
    switch (who) {
    case Friend::Nakato:
        break; // Kato's twin: same skin
    case Friend::Mukisa:
        skin = rgb(0xE8B48E);
        shade = rgb(0xC98A66);
        break;
    case Friend::Apio:
        skin = rgb(0xF6C2B4);
        shade = rgb(0xDE9A8A);
        break;
    case Friend::Wanjala:
        skin = rgb(0xE6A9A0);
        shade = rgb(0xC07C74);
        break;
    }
    drawCritter(foot, pose, skin, shade, time);

    // Accessories, in the same local frame as the body.
    rlPushMatrix();
    rlTranslatef(foot.x, foot.y, 0);
    rlScalef(pose.facing * pose.squashX, pose.squashY, 1);
    const Vec2 head{17, -29};
    switch (who) {
    case Friend::Nakato: { // kitenge head-wrap, orange and indigo
        const auto& k = pal::kKitenge[0];
        ellipse({head.x - 2, head.y - 12}, 15, 8, pal::kKatoLine);
        ellipse({head.x - 2, head.y - 12}, 13, 6.5f, k[0]);
        for (int i = 0; i < 4; ++i)
            DrawCircleV({head.x - 10 + static_cast<float>(i) * 6, head.y - 12}, 1.8f, k[1]);
        ellipse({head.x - 12, head.y - 18}, 5, 6, k[2]); // the knot
        break;
    }
    case Friend::Mukisa: // wide woven sun hat
        ellipse({head.x - 1, head.y - 11}, 22, 4.5f, rgb(0x8A5A2B));
        ellipse({head.x - 1, head.y - 12}, 20, 3.5f, rgb(0xE0B060));
        ellipse({head.x - 1, head.y - 17}, 10, 7, rgb(0xE0B060));
        DrawRectangle(static_cast<int>(head.x - 10), static_cast<int>(head.y - 15), 20, 3,
                      rgb(0xC0392B));
        break;
    case Friend::Apio: // colourful bead necklace
        for (int i = 0; i < 7; ++i) {
            const float a = 0.4f + static_cast<float>(i) * 0.35f;
            DrawCircleV({head.x - 6 + std::cos(a) * 10, head.y + 9 + std::sin(a) * 5}, 2.4f,
                        pal::kKitenge[i % 5][1 + i % 2]);
        }
        break;
    case Friend::Wanjala: // green and gold scarf
        ellipse({head.x - 6, head.y + 11}, 12, 5, rgb(0x2B9348));
        DrawRectangleRounded({head.x - 16, head.y + 10, 7, 16}, 0.5f, 4, rgb(0x2B9348));
        DrawRectangle(static_cast<int>(head.x - 16), static_cast<int>(head.y + 20), 7, 3,
                      rgb(0xFFBA08));
        break;
    }
    rlPopMatrix();
}

void Art::drawKizikiza(Vec2 c, const KizPose& p, float time) {
    const float s = p.scale;
    const bool asleep = p.mood == 3;
    const float a = p.alpha;
    rlPushMatrix();
    rlTranslatef(c.x, c.y, 0);
    if (asleep) rlScalef(1.12f, 0.82f, 1); // flattened, heavy, resting
    rlScalef(s, s, 1);

    // Six legs (three per side), paddling slowly in the air, tucked when asleep.
    for (int side = -1; side <= 1; side += 2)
        for (int k = 0; k < 3; ++k) {
            const float ph = time * (p.mood == 1 ? 9.0f : 3.5f) + static_cast<float>(k) * 2.1f +
                             (side > 0 ? 1.0f : 0.0f);
            const float swing = asleep ? 0.0f : std::sin(ph) * 5.0f;
            const Vector2 hip{static_cast<float>(side) * (6.0f + 7.0f * static_cast<float>(k)),
                              6.0f};
            const Vector2 knee{static_cast<float>(side) * (20.0f + 8.0f * static_cast<float>(k)) +
                                   swing,
                               asleep ? 12.0f : -4.0f + swing * 0.4f};
            const Vector2 tip{static_cast<float>(side) * (24.0f + 10.0f * static_cast<float>(k)) +
                                  swing * 1.4f,
                              asleep ? 20.0f : 24.0f + std::cos(ph) * 4.0f};
            DrawLineEx(hip, knee, 3.2f, fade(pal::kShadow, a));
            DrawLineEx(knee, tip, 2.4f, fade(pal::kShadow, a));
            DrawCircleV(tip, 2.0f, fade(pal::kShadowEdge, a));
        }

    // Smoky body: overlapping puffs whose sizes breathe at different speeds.
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < 9; ++i) {
            const float ang = static_cast<float>(i) / 9.0f * kTau + time * 0.3f;
            const float wob =
                std::sin(time * (1.7f + 0.3f * static_cast<float>(i)) + static_cast<float>(i));
            const float dist = (i == 0) ? 0.0f : 12.0f + 3.0f * wob;
            const Vector2 pc{std::cos(ang) * dist, std::sin(ang) * dist * 0.7f};
            const float r = (i == 0 ? 22.0f : 14.0f + 2.5f * wob);
            if (pass == 0)
                DrawCircleV(pc, r + 3.5f, fade(pal::kShadowEdge, 0.45f * a)); // soft lighter rim
            else
                DrawCircleV(pc, r, fade(pal::kShadow, 0.96f * a));
        }

    // Eyes
    const float lx = p.lookX * 3.0f;
    if (asleep) {
        for (int e = -1; e <= 1; e += 2)
            DrawRing({static_cast<float>(e) * 8.0f, -4.0f}, 3.5f, 5.2f, 20, 160, 10,
                     fade(rgb(0xB8A6D9), a));
        // Countdown ring: how long until Kizikiza wakes.
        DrawRing({0, 0}, 34.0f, 38.0f, -90.0f, -90.0f + 360.0f * p.sleepFraction, 40,
                 fade(pal::kFfene, 0.85f * a));
        DrawRing({0, 0}, 34.0f, 38.0f, -90.0f + 360.0f * p.sleepFraction, 270.0f, 40,
                 fade(WHITE, 0.15f * a));
    } else {
        const Color glow =
            p.mood == 1 ? rgb(0xFF8A3D) : (p.mood == 2 ? rgb(0xFFB35C) : rgb(0xE9E2FF));
        const float eyeH = p.mood == 1 ? 3.2f : 5.5f;
        const float blink = std::fmod(time, 4.3f) < 0.12f ? 0.15f : 1.0f;
        for (int e = -1; e <= 1; e += 2) {
            const Vec2 ec{static_cast<float>(e) * 8.0f + lx, -5.0f};
            ellipse(ec, 6.5f, (eyeH + 1.5f) * blink, fade(glow, 0.35f * a));
            ellipse(ec, 4.6f, eyeH * blink, fade(glow, a));
            ellipse({ec.x + lx * 0.4f, ec.y + 0.5f}, 1.8f, eyeH * 0.6f * blink,
                    fade(pal::kNight, a));
        }
        if (p.mood == 2) { // chomping mouth
            const float open = 2.0f + p.chew * 7.0f;
            ellipse({lx, 9.0f}, 9.0f, open, fade(rgb(0x120812), a));
            for (int t = -1; t <= 1; ++t)
                DrawTriangle({static_cast<float>(t) * 5.0f - 2.0f + lx, 9.0f - open},
                             {static_cast<float>(t) * 5.0f + lx, 9.0f - open + 4.0f},
                             {static_cast<float>(t) * 5.0f + 2.0f + lx, 9.0f - open},
                             fade(WHITE, 0.8f * a));
        }
    }
    rlPopMatrix();
}

void Art::drawTether(Vec2 from, Vec2 to, float time, float alpha) {
    // A drooping, rippling thread of shadow between Kato and Kizikiza.
    constexpr int kSegs = 14;
    Vec2 prev = from;
    for (int i = 1; i <= kSegs; ++i) {
        const float t = static_cast<float>(i) / kSegs;
        Vec2 p = lerp(from, to, t);
        p.y += std::sin(t * kPi) * 18.0f;                                   // sag
        p.x += std::sin(time * 4.0f + t * 9.0f) * 2.5f * std::sin(t * kPi); // ripple
        DrawLineEx(rv(prev), rv(p), 4.0f - 2.5f * t,
                   fade(pal::kShadow, alpha * (0.55f - 0.25f * t)));
        prev = p;
    }
}

void Art::drawFfene(Vec2 c, float time, float scale) {
    const float bob = std::sin(time * 3.0f) * 3.0f;
    const Vec2 p{c.x, c.y + bob};
    const float s = scale;
    // Glow
    DrawCircleV(rv(p), 22 * s, fade(pal::kFfene, 0.18f + 0.06f * std::sin(time * 5)));
    // A jackfruit bulb: golden, slightly lumpy, with a highlight and seed tip
    ellipse(p, 11.5f * s, 14.5f * s, rgb(0xB8741A));
    ellipse(p, 10.0f * s, 13.0f * s, pal::kFfene);
    ellipse({p.x + 3 * s, p.y + 3 * s}, 6 * s, 8 * s, rgb(0xF5A800));
    ellipse({p.x - 3.5f * s, p.y - 5 * s}, 3 * s, 4.5f * s, fade(WHITE, 0.6f));
    ellipse({p.x + 1 * s, p.y - 12 * s}, 3 * s, 2.2f * s, rgb(0x7A4A24));
    // Sparkle
    const float sp = std::fmod(time * 0.7f, 1.0f);
    if (sp < 0.25f) {
        const float r = std::sin(sp / 0.25f * kPi) * 6.0f * s;
        DrawLineEx({p.x + 10 * s - r, p.y - 10 * s}, {p.x + 10 * s + r, p.y - 10 * s}, 2, WHITE);
        DrawLineEx({p.x + 10 * s, p.y - 10 * s - r}, {p.x + 10 * s, p.y - 10 * s + r}, 2, WHITE);
    }
}

void Art::drawBananaLeaf(Vec2 base, float length, float angle, Color c) {
    // A banana leaf is a long, wide paddle that arches out and droops, with a
    // pale midrib and edges torn into strips by the wind.
    const Vec2 dir{std::cos(angle), std::sin(angle)};
    constexpr int kSegs = 18;
    const auto spine = [&](float t) {
        // Arch up a little, then droop under its own weight.
        return base + dir * (length * t) +
               Vec2{0, -std::sin(t * kPi * 0.6f) * length * 0.10f + t * t * length * 0.45f};
    };
    const auto width = [&](float t) {
        return std::sin(std::min(1.0f, 0.12f + t * 0.95f) * kPi) * length * 0.21f;
    };
    for (int i = 0; i < kSegs; ++i) {
        const float t0 = static_cast<float>(i) / kSegs;
        const float t1 = static_cast<float>(i + 1) / kSegs;
        const Vec2 a0 = spine(t0);
        const Vec2 a1 = spine(t1);
        const Vec2 d = (a1 - a0).normalized();
        const Vec2 nrm{-d.y, d.x};
        const float tearL = (i == 11) ? 0.6f : 1.0f; // one or two wind tears
        const float tearR = (i == 7 || i == 14) ? 0.65f : 1.0f;
        const Vec2 l0 = a0 + nrm * width(t0);
        const Vec2 l1 = a1 + nrm * width(t1) * tearL;
        const Vec2 r0 = a0 - nrm * width(t0);
        const Vec2 r1 = a1 - nrm * width(t1) * tearR;
        DrawTriangle(rv(a0), rv(l1), rv(l0), c);
        DrawTriangle(rv(a0), rv(a1), rv(l1), c);
        DrawTriangle(rv(a0), rv(r0), rv(r1), mix(c, BLACK, 0.12f));
        DrawTriangle(rv(a0), rv(r1), rv(a1), mix(c, BLACK, 0.12f));
        DrawLineEx(rv(a0), rv(a1), 2.0f, mix(c, WHITE, 0.25f)); // midrib
    }
}

} // namespace alba
