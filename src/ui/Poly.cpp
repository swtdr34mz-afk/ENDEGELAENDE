/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
#include "Poly.h"
#include "Render.h"
#include <cmath>

namespace poly
{
namespace
{
struct V { float x, y, z; };
inline V nrm(V v) { const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); return l > 0 ? V{v.x / l, v.y / l, v.z / l} : V{0, 0, 1}; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float cl(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
inline float sstep(float a, float b, float x) { const float t = cl((x - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
inline float hashf(int x, int y, juce::uint32 s)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}
inline float vnoise(float x, float y, juce::uint32 s)
{
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float fx = x - (float)xi, fy = y - (float)yi;
    const float u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
    const float a = hashf(xi, yi, s), b = hashf(xi + 1, yi, s), c = hashf(xi, yi + 1, s), d = hashf(xi + 1, yi + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
inline float fbm(float x, float y, juce::uint32 s)
{
    float a = 0.5f, t = 0.0f;
    for (int o = 0; o < 4; ++o) { t += a * vnoise(x, y, s + (juce::uint32)o * 31u); x *= 2.03f; y *= 2.03f; a *= 0.5f; }
    return t;
}
inline float toS(float lin) { lin = cl(lin); return lin <= 0.0031308f ? 12.92f * lin : 1.055f * std::pow(lin, 1.0f / 2.4f) - 0.055f; }
inline float toL(float s) { return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); }
inline juce::uint8 b8(float lin) { return (juce::uint8)std::lround(toS(lin) * 255.0f); }
/* the lamp: up and to the left of the machine, a little in front; the eye straight above, a little toward the player */
const V LIGHT = nrm({-0.48f, -0.58f, 0.66f});
const V EYE = nrm({0.0f, 0.22f, 1.0f});
const V HALF = nrm({LIGHT.x + EYE.x, LIGHT.y + EYE.y, LIGHT.z + EYE.z});

juce::Image newImage(int w, int h)
{   /* pixels written by hand: a software image, or Windows keeps it on the graphics card and the writes never land */
    return juce::Image(juce::Image::ARGB, juce::jmax(1, w), juce::jmax(1, h), true, juce::SoftwareImageType());
}
} // namespace

/* ------------------------------------------------------------------------------------------------ the case */
juce::Image face(float w, float h, float sc, juce::uint32 seed)
{
    const int W = (int)std::lround(w * sc), H = (int)std::lround(h * sc);
    auto img = newImage(W, H);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float base[3] = {toL(0.235f), toL(0.250f), toL(0.270f)};   /* gunmetal: a cool dark grey */
    const float rad = 34.0f;
    dfui::parallelRows(H, [&](int py) {
        for (int px = 0; px < W; ++px) {
            const float x = ((float)px + 0.5f) / sc, y = ((float)py + 0.5f) / sc;
            /* the rounded corners, and the soft roll of the case's edge (a machined chamfer catching the lamp) */
            const float qx = std::max(std::max(rad - x, x - (w - rad)), 0.0f), qy = std::max(std::max(rad - y, y - (h - rad)), 0.0f);
            const float dEdge = rad - std::sqrt(qx * qx + qy * qy);   /* inside: > 0, the distance to the outline */
            const float edgeIn = std::min(std::min(x, w - x), std::min(y, h - y));
            const float dist = (qx > 0.0f && qy > 0.0f) ? dEdge : edgeIn;
            const float cover = cl(dist * sc + 0.5f);
            if (cover <= 0.0f) { bd.setPixelColour(px, py, juce::Colours::transparentBlack); continue; }
            /* the bead-blasted grain: tiny round dents, each throws the lamp its own way */
            const float gx = (vnoise(x * 6.5f, y * 6.5f, seed) - 0.5f), gy = (vnoise(x * 6.5f + 17.0f, y * 6.5f - 9.0f, seed + 7u) - 0.5f);
            V n = nrm({gx * 0.09f, gy * 0.09f, 1.0f});
            /* the chamfer: within 5 units of the edge the face rolls off */
            if (dist < 5.0f) {
                const float t = 1.0f - dist / 5.0f;
                float ex = 0.0f, ey = 0.0f;
                if (qx > 0.0f || qy > 0.0f) { const float l = std::sqrt(qx * qx + qy * qy) + 1e-4f; ex = (x < w * 0.5f ? -qx : qx) / l; ey = (y < h * 0.5f ? -qy : qy) / l; }
                else if (edgeIn == x) ex = -1.0f; else if (edgeIn == w - x) ex = 1.0f; else if (edgeIn == y) ey = -1.0f; else ey = 1.0f;
                n = nrm({n.x + ex * t * 1.4f, n.y + ey * t * 1.4f, n.z});
            }
            const float diff = std::max(0.0f, dot(n, LIGHT));
            /* the lamp in the matte metal: a broad soft reflection up left (anodised aluminium is a little glossy),
               fading over the face; under it a wider glow of the room */
            const float lx = x / w, ly = y / h;
            const float pool = std::exp(-((lx - 0.20f) * (lx - 0.20f) * 5.5f + (ly - 0.10f) * (ly - 0.10f) * 4.5f));
            const float glow = std::exp(-((lx - 0.35f) * (lx - 0.35f) * 1.2f + (ly - 0.2f) * (ly - 0.2f) * 1.0f));
            const float nh = std::max(0.0f, dot(n, HALF));
            /* grease: a few thumb-sized smudges and wipe marks - only a change in the sheen, a hair darker */
            const float sm = sstep(0.62f, 0.78f, fbm(x * 0.022f + 40.0f, y * 0.022f, seed + 41u)) * sstep(0.45f, 0.7f, vnoise(x * 0.09f, y * 0.09f, seed + 43u));
            const float spec = std::pow(nh, 18.0f - 4.0f * sm) * (0.06f + 0.24f * pool + 0.015f * sm);
            /* the anodising isn't perfectly even, and years of hands: a faint polish low in the middle, grime at the edges */
            const float cloud = fbm(x * 0.012f, y * 0.012f, seed + 3u) - 0.5f;
            const float polish = std::exp(-((lx - 0.5f) * (lx - 0.5f) * 6.0f + (ly - 0.78f) * (ly - 0.78f) * 14.0f)) * 0.05f;
            const float grime = (1.0f - sstep(0.0f, 30.0f, dist)) * 0.18f;
            const float vign = 1.0f - 0.16f * sstep(0.35f, 1.0f, std::sqrt((lx - 0.3f) * (lx - 0.3f) + (ly - 0.25f) * (ly - 0.25f) * 1.3f));
            const float speck = hashf(px, py, seed + 11u);
            const float micro = (hashf(px, py, seed + 19u) - 0.5f) * 0.03f;   /* the blasting's tiny dents, below the pixel */
            float k = (0.44f + 0.58f * diff + 0.05f * glow + cloud * 0.06f + polish) * vign * (1.0f + micro) * (1.0f - 0.04f * sm);
            k *= 1.0f - grime;
            float r = base[0] * k + spec, gg = base[1] * k + spec, b = base[2] * k + spec * 1.03f;
            if (speck < 0.0004f) { r *= 0.75f; gg *= 0.75f; b *= 0.75f; }           /* a dark fleck in the grain */
            const float a = cover;
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(toS(r), toS(gg), toS(b), a));
        }
    });
    return img;
}

/* ------------------------------------------------------------------------------------------------ a knob */
juce::Image knob(float d, bool dark, bool dot_, juce::uint32 seed, float sc, float angle)
{
    const float m = knobMargin(d), S = d + 2.0f * m;
    const int N = juce::jmax(4, (int)std::lround(S * sc));
    auto img = newImage(N, N);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float R = d * 0.5f;
    /* each its own: a hair of a different grey, its grain turned, where the thumb has polished it, grime in its fillet */
    const float tone = (hashf(1, 2, seed) - 0.5f) * 0.05f;
    const float thumbA = hashf(3, 4, seed) * 6.2832f, thumbR = 0.15f + 0.25f * hashf(5, 6, seed);
    const float tx = std::cos(thumbA) * thumbR * R, ty = std::sin(thumbA) * thumbR * R;
    const float grimeAmt = 0.4f + 0.6f * hashf(7, 8, seed);
    const float albedo = dark ? toL(0.085f) : toL(0.80f + tone);
    const float sideTop = -0.05f * R, sideBase = 0.10f * R;   /* the top seen a little higher than the foot: the side shows below */
    const float dotR = d * 0.055f, dotD = R * 0.6f;
    const float dX = std::sin(angle) * dotD, dY = -std::cos(angle) * dotD + sideTop;
    dfui::parallelRows(N, [&](int py) {
        for (int px = 0; px < N; ++px) {
            const float x = ((float)px + 0.5f) / sc - S * 0.5f, y = ((float)py + 0.5f) / sc - S * 0.5f;
            const float aa = 0.7f / sc;
            /* the shadow on the face: soft, down and right of the knob (the lamp up left), and a dark contact ring */
            const float sx = x - R * 0.26f, sy = y - R * 0.24f;
            const float sd = std::sqrt(sx * sx + sy * sy);
            const float cd = std::sqrt(x * x + (y - sideBase) * (y - sideBase));
            const float pen = (1.0f - sstep(R * 0.7f, R * 1.38f, sd)) * 0.48f;        /* the lamp's soft shadow */
            const float ao = (1.0f - sstep(R * 0.98f, R * 1.22f, cd)) * 0.62f;         /* the dark ring where it meets the face */
            const float sky = (1.0f - sstep(R * 0.9f, R * 1.6f, cd)) * 0.16f;          /* the room's light, blocked all round */
            float shadow = 1.0f - (1.0f - pen) * (1.0f - ao) * (1.0f - sky);
            /* the top and the side */
            const float ty0 = y - sideTop;
            const float rt = std::sqrt(x * x + ty0 * ty0);
            const float topCover = cl((R * 0.975f - rt) / aa + 0.5f);
            const float baseCover = cl((R - cd) / aa + 0.5f) * (y > sideTop ? 1.0f : 0.0f);
            /* the side: between the top's outline and the foot's, a vertical wall facing the player */
            float sideL = 0.0f;
            float sideCover = baseCover * (1.0f - topCover);
            if (sideCover > 0.0f) {
                const float ax = x / R;
                V n = nrm({ax, 0.55f, 0.2f});
                const float diffS = std::max(0.0f, dot(n, LIGHT)) * 0.6f + 0.12f;
                const float streak = (vnoise(x * 7.0f, 0.0f, seed + 9u) - 0.5f) * 0.035f;   /* the turning lines on the side */
                const float foot = sstep(sideTop, sideBase + R * 0.05f, y - std::sqrt(std::max(0.0f, R * R - x * x)) + R);   /* darker toward the face */
                sideL = albedo * (diffS + 0.10f + streak) * (0.85f - 0.25f * foot) + std::pow(std::max(0.0f, dot(n, HALF)), 12.0f) * (dark ? 0.05f : 0.12f);
            }
            float topL = 0.0f;
            if (topCover > 0.0f) {
                /* the flat top, then a soft fillet over the last quarter of the radius */
                const float f0 = R * 0.72f;
                V n{0, 0, 1};
                float fil = 0.0f;
                if (rt > f0) {
                    fil = cl((rt - f0) / (R * 0.975f - f0));
                    const float phi = fil * fil * 1.35f;
                    n = nrm({std::sin(phi) * x / (rt + 1e-4f), std::sin(phi) * ty0 / (rt + 1e-4f), std::cos(phi)});
                }
                /* the bead-blasted grain (finer than the case's, turned per knob) and its sparkle-free micro tone */
                const float gx = vnoise(x * 5.5f + tone * 90.0f, y * 5.5f, seed + 13u) - 0.5f, gy = vnoise(x * 5.5f - 31.0f, y * 5.5f, seed + 17u) - 0.5f;
                n = nrm({n.x + gx * 0.10f, n.y + gy * 0.10f, n.z});
                const float micro = (hashf(px, py, seed + 5u) - 0.5f) * (dark ? 0.05f : 0.035f);
                /* the lamp: a broad softbox (wrapped diffuse), the room's light from above, the softbox's wide
                   reflection on the fillet (a bright crescent up left, a dark one down right) and a small glint */
                const float ndl = dot(n, LIGHT);
                const float diff = std::max(0.0f, (ndl + 0.25f) / 1.25f);
                const float room = 0.18f + 0.14f * (-n.y) + 0.06f * n.z;
                const float thumb = std::exp(-((x - tx) * (x - tx) + (ty0 - ty) * (ty0 - ty)) / (R * R * 0.12f));
                const float nh = std::max(0.0f, dot(n, HALF));
                const float sheen = std::pow(nh, dark ? 7.0f : 10.0f) * (dark ? 0.07f + 0.05f * thumb : 0.13f + 0.08f * thumb);
                const float rim = fil * std::pow(nh, 4.0f) * (dark ? 0.10f : 0.22f);
                const float glint = std::pow(nh, 90.0f) * (dark ? 0.18f : 0.28f) * (0.6f + 0.4f * fil);
                /* the fillet: darker where it turns away (occlusion), a polished ring where fingers grip it,
                   grime packed in on the lower side */
                const float occl = 1.0f - 0.30f * sstep(R * 0.80f, R * 0.975f, rt) * (0.5f + 0.5f * std::max(0.0f, ty0 / R + 0.3f));
                const float grip = sstep(0.55f, 0.85f, fil) * (1.0f - sstep(0.85f, 1.0f, fil)) * vnoise(std::atan2(ty0, x) * 9.0f, 1.0f, seed + 23u);
                const float grime = sstep(R * 0.86f, R * 0.97f, rt) * grimeAmt * vnoise(std::atan2(ty0, x) * 6.0f, 0.0f, seed + 21u) * (dark ? 0.15f : 0.28f) * (0.4f + 0.6f * sstep(-0.2f, 0.6f, ty0 / R));
                topL = albedo * (room + 0.78f * diff) * occl * (1.0f - grime) * (1.0f + micro) + sheen + rim + glint + grip * (dark ? 0.02f : 0.05f);
                if (dark) topL += albedo * 0.10f * (hashf(px, py, seed) - 0.5f);
                /* the dot: sunk into the top - its upper wall in shadow, its lower wall catching the lamp */
                if (dot_) {
                    const float dd = std::sqrt((x - dX) * (x - dX) + (y - dY) * (y - dY));
                    const float dc = cl((dotR - dd) / aa + 0.5f);
                    if (dc > 0.0f) {
                        const float wall = sstep(dotR * 0.45f, dotR, dd);
                        const float side = ((x - dX) * 0.6f + (y - dY) * 0.75f) / (dotR + 1e-4f);   /* + toward the lower right */
                        float dl = dark ? toL(0.86f) * (0.75f + 0.25f * diff) : toL(0.44f);
                        dl *= 1.0f + wall * 0.35f * side;
                        topL = topL * (1.0f - dc) + dl * dc;
                    }
                }
            }
            const float bodyCover = std::max(topCover, baseCover);
            const float lum = topCover > 0.0f ? topL * topCover + sideL * (1.0f - topCover) : sideL;
            const float tint = dark ? 1.0f : 1.012f;   /* the aluminium a breath cooler than grey */
            const float a = bodyCover + (1.0f - bodyCover) * shadow;
            if (a <= 0.001f) { bd.setPixelColour(px, py, juce::Colours::transparentBlack); continue; }
            const float k = bodyCover / a;   /* (a colour over its own alpha: black shadow under a lit body) */
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(toS(lum) * k, toS(lum) * k, toS(lum * tint) * k, a));
        }
    });
    return img;
}

/* ------------------------------------------------------------------------------------------------ a rubber key */
juce::Image key(float w, float h, juce::uint32 seed, float sc, float pressed)
{
    const float M = KEY_MARGIN, TW = w + 2 * M, TH = h + 2 * M;
    const int W = (int)std::lround(TW * sc), H = (int)std::lround(TH * sc);
    auto img = newImage(W, H);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float rad = std::min(w, h) * 0.11f, alb = toL(0.105f + (hashf(1, 1, seed) - 0.5f) * 0.01f);
    const float wear = 0.5f + 0.5f * hashf(2, 3, seed);
    dfui::parallelRows(H, [&](int py) {
        for (int px = 0; px < W; ++px) {
            const float x = ((float)px + 0.5f) / sc - M, y = ((float)py + 0.5f) / sc - M - pressed * 0.6f;
            const float qx = std::max(std::max(rad - x, x - (w - rad)), 0.0f), qy = std::max(std::max(rad - y, y - (h - rad)), 0.0f);
            const float inside = (qx > 0 && qy > 0) ? rad - std::sqrt(qx * qx + qy * qy) : std::min(std::min(x, w - x), std::min(y, h - y));
            const float cover = cl(inside * sc + 0.5f);
            /* its shadow in the well: a dark rim below and right */
            const float sxq = x - 0.8f, syq = y - 1.2f;
            const float qx2 = std::max(std::max(rad - sxq, sxq - (w - rad)), 0.0f), qy2 = std::max(std::max(rad - syq, syq - (h - rad)), 0.0f);
            const float in2 = (qx2 > 0 && qy2 > 0) ? rad - std::sqrt(qx2 * qx2 + qy2 * qy2) : std::min(std::min(sxq, w - sxq), std::min(syq, h - syq));
            const float shadow = cl((in2 + 2.5f) / 2.5f) * 0.8f * (1.0f - pressed * 0.5f);
            if (cover <= 0.0f && shadow <= 0.0f) { bd.setPixelColour(px, py, juce::Colours::transparentBlack); continue; }
            /* the rubber: a soft rounded top edge (1.8 units), a faint orange peel, polished where fingers land */
            V n{0, 0, 1};
            if (inside < 2.2f) {
                const float t = 1.0f - cl(inside / 2.2f);
                float ex = 0, ey = 0;
                if (qx > 0 || qy > 0) { const float l = std::sqrt(qx * qx + qy * qy) + 1e-4f; ex = (x < w * 0.5f ? -qx : qx) / l; ey = (y < h * 0.5f ? -qy : qy) / l; }
                else { const float dl = x, dr = w - x, dt = y, db = h - y, mn = std::min(std::min(dl, dr), std::min(dt, db));
                       if (mn == dl) ex = -1; else if (mn == dr) ex = 1; else if (mn == dt) ey = -1; else ey = 1; }
                n = nrm({ex * t * 1.6f, ey * t * 1.6f, 1.0f});
            }
            n = nrm({n.x + (vnoise(x * 2.4f, y * 2.4f, seed) - 0.5f) * 0.12f, n.y + (vnoise(x * 2.4f + 5, y * 2.4f, seed + 3u) - 0.5f) * 0.12f, n.z});
            const float cx = x / w - 0.5f, cy = y / h - 0.55f;
            const float polish = std::exp(-(cx * cx + cy * cy) * 9.0f) * wear;
            const float diff = std::max(0.0f, dot(n, LIGHT));
            const float spec = std::pow(std::max(0.0f, dot(n, HALF)), 14.0f) * (0.035f + 0.05f * polish);
            const float dirt = (1.0f - cl(inside / 3.0f)) * 0.25f;
            const float lum = alb * (0.45f + 0.75f * diff) * (1.0f - dirt) + spec;
            const float a = cover + (1.0f - cover) * shadow;
            const float v = toS(lum) * cover / a;
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(v, v, v * 1.02f, a));
        }
    });
    return img;
}

/* ------------------------------------------------------------------------------------------------ a key's light */
void lightBar(juce::Graphics &g, juce::Rectangle<float> bar, juce::Colour c, float on, juce::Rectangle<float> clip)
{
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(clip.toNearestInt());
    const float r = bar.getHeight() * 0.5f;
    /* off: the diffuser under the rubber, a dark grey bar */
    g.setColour(juce::Colour(0xff2b2d30));
    g.fillRoundedRectangle(bar, r);
    if (on <= 0.01f) {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawRoundedRectangle(bar, r, 0.6f);
        return;
    }
    /* on: a soft glow on the rubber around it (inside the key), the bar itself bright, its core nearly white */
    for (int i = 4; i >= 1; --i) {
        const float e = (float)i * 2.2f;
        g.setColour(c.withAlpha(0.045f * on * (5.0f - (float)i)));
        g.fillRoundedRectangle(bar.expanded(e, e * 0.8f), r + e);
    }
    g.setColour(c.withMultipliedBrightness(0.85f).withAlpha(on));
    g.fillRoundedRectangle(bar, r);
    g.setColour(c.interpolatedWith(juce::Colours::white, 0.65f).withAlpha(on));
    g.fillRoundedRectangle(bar.reduced(bar.getWidth() * 0.06f, bar.getHeight() * 0.28f), r * 0.6f);
}
} // namespace poly
