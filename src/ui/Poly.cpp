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
            /* bead-blasted: matte, the light even; what shows is a fine sandy grain (pixel fine, salt and pepper)
               and, at the edge, the machined chamfer catching the light */
            float edgeLit = 0.0f;
            if (dist < 4.0f) {
                const float t = 1.0f - dist / 4.0f;
                const bool top = y < h * 0.5f;
                edgeLit = t * (top ? 0.18f : -0.25f);
            }
            const float lx = x / w, ly = y / h;
            /* the light: a big soft source up and to the left - the back of the case brightest, falling off toward
               the front and the right, with a broad lighter band across the upper middle */
            const float broad = 0.90f + 0.12f * (1.0f - ly) + 0.06f * (1.0f - lx) + 0.06f * std::exp(-((ly - 0.32f) * (ly - 0.32f)) * 14.0f);
            const float cloud = (fbm(x * 0.010f, y * 0.010f, seed + 3u) - 0.5f) * 0.05f;      /* the anodising not quite even */
            const float sm = sstep(0.64f, 0.80f, fbm(x * 0.022f + 40.0f, y * 0.022f, seed + 41u)) * sstep(0.5f, 0.75f, vnoise(x * 0.09f, y * 0.09f, seed + 43u));
            const float grain = (hashf(px, py, seed + 19u) - 0.5f) * 0.22f + (vnoise(x * 5.0f, y * 5.0f, seed) - 0.5f) * 0.14f
                              + (vnoise(x * 1.3f, y * 1.3f, seed + 2u) - 0.5f) * 0.04f;
            const float grime = (1.0f - sstep(0.0f, 24.0f, dist)) * 0.10f;
            float k = (0.92f * broad + cloud + edgeLit) * (1.0f + grain * (1.0f - 0.6f * sm)) * (1.0f - grime) * (1.0f - 0.03f * sm);
            float r = base[0] * k, gg = base[1] * k, b = base[2] * k;
            const float speck = hashf(px, py, seed + 11u);
            if (speck < 0.0004f) { r *= 0.7f; gg *= 0.7f; b *= 0.7f; }
            const float a = cover;
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(toS(r), toS(gg), toS(b), a));
        }
    });
    return img;
}

/* ------------------------------------------------------------------------------------------------ a knob */
/* After the original's photos: a machined, bead-blasted cylinder - matte, no gloss, a fine sandy grain; the light a
   big softbox above and a little in front, so the top is evenly lit, a thin bright chamfer runs round its lower edge,
   the side shows below it in shadow, and the knob throws a long, very soft shadow down onto the case. */
juce::Image knob(float d, bool dark, bool dot_, juce::uint32 seed, float sc, float angle)
{
    const float m = knobMargin(d), S = d + 2.0f * m;
    const int N = juce::jmax(4, (int)std::lround(S * sc));
    auto img = newImage(N, N);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float R = d * 0.5f;
    const float tone = (hashf(1, 2, seed) - 0.5f) * 0.04f;            /* each a hair different */
    const float thumbA = hashf(3, 4, seed) * 6.2832f, thumbR = 0.1f + 0.3f * hashf(5, 6, seed);
    const float tx = std::cos(thumbA) * thumbR * R, ty = std::sin(thumbA) * thumbR * R;
    const float wear = hashf(7, 8, seed);
    const float alb = dark ? 0.024f : 0.78f + tone;                    /* (linear) */
    const float topY = 0.0f;                                           /* seen straight from above: no side shows */
    const float footY = 0.0f;
    const float dotR = d * 0.055f, dotD = R * 0.62f;
    const float dX = std::sin(angle) * dotD, dY = -std::cos(angle) * dotD + topY;
    dfui::parallelRows(N, [&](int py) {
        for (int px = 0; px < N; ++px) {
            const float x = ((float)px + 0.5f) / sc - S * 0.5f, y = ((float)py + 0.5f) / sc - S * 0.5f;
            const float aa = 0.75f / sc;
            /* the shadow: long and soft, straight down (the light above and in front), a dark contact line */
            /* (the light up and to the left: the shadow falls down and to the right, long, its edge very soft; it has
               faded out completely a good way inside the picture - no box) */
            const float sx0 = x - R * 0.42f, sy0 = y - R * 0.62f;
            const float sd = std::sqrt(sx0 * sx0 * 0.85f + sy0 * sy0 * 0.62f);
            const float soft = (1.0f - sstep(R * 0.35f, R * 1.55f, sd)) * 0.60f;
            const float cd = std::sqrt(x * x + (y - footY) * (y - footY));
            const float dirC = cl(0.15f + 0.85f * (x * 0.45f + (y - footY) * 0.89f) / (cd + 1e-4f));   /* (only on the lower right: the light comes from the upper left) */
            const float contact = (1.0f - sstep(R * 0.98f, R * 1.12f, cd)) * 0.50f * dirC;
            const float around = (1.0f - sstep(R * 0.95f, R * 1.6f, cd)) * 0.10f;
            const float shadow = 1.0f - (1.0f - soft) * (1.0f - contact) * (1.0f - around);
            const float ty0 = y - topY;
            const float rt = std::sqrt(x * x + ty0 * ty0);
            const float topCover = cl((R * 0.985f - rt) / aa + 0.5f);
            const float baseCover = cl((R - cd) / aa + 0.5f) * (y > topY ? 1.0f : 0.0f);
            const float body = std::max(topCover, baseCover);
            const float grain = (hashf(px, py, seed + 3u) - 0.5f) * (dark ? 0.40f : 0.16f)   /* the sandy grain, pixel fine */
                              + (vnoise(x * 6.0f, y * 6.0f, seed + 9u) - 0.5f) * (dark ? 0.25f : 0.08f);
            float lum = 0.0f;
            if (body > 0.0f) {
                if (topCover > 0.0f) {
                    /* straight from above (as the photos): a flat disc, its edge a rounded bevel over the last tenth -
                       the bevel's lower half catches the light as a thin bright rim, its upper right turns a hair
                       darker; the disc itself falls off softly from the upper left to the lower right */
                    const float bev = sstep(R * 0.88f, R * 0.985f, rt);
                    const float ang = std::atan2(ty0, x);                     /* 0 right, +pi/2 down */
                    const float below = std::max(0.0f, std::sin(ang));        /* 1 at the bottom of the rim */
                    const float upRight = std::max(0.0f, std::cos(ang - 0.25f * 3.14159f - 3.14159f) ) ;
                    float k = 0.90f - 0.06f * (x + ty0) / R;
                    k += bev * (0.38f * below * below * (1.0f - sstep(R * 0.95f, R * 0.985f, rt) * 0.4f) - 0.06f * std::max(0.0f, -std::sin(ang)) * std::max(0.0f, std::cos(ang)));
                    k -= 0.04f * bev * upRight;
                    const float th = std::exp(-((x - tx) * (x - tx) + (ty0 - ty) * (ty0 - ty)) / (R * R * 0.15f)) * wear;
                    k += th * (dark ? 0.6f : 0.03f);
                    lum = alb * k * (1.0f + grain * (1.0f - 0.5f * th));
                    if (dark) lum += 0.004f * th + bev * below * 0.035f;
                    if (dot_) {   /* the dot: flat, darker grey (on the black knob: white), its upper rim in shadow */
                        const float dd = std::sqrt((x - dX) * (x - dX) + (y - dY) * (y - dY));
                        const float dc = cl((dotR - dd) / aa + 0.5f);
                        if (dc > 0.0f) {
                            const float rimShade = sstep(dotR * 0.55f, dotR, dd) * std::max(0.0f, -(y - dY) / dotR) * 0.25f;
                            const float dl = (dark ? 0.85f : 0.20f) * (1.0f - rimShade) * (1.0f + grain * 0.5f);
                            lum = lum * (1.0f - dc) + dl * dc;
                        }
                    }
                }
                if (topCover < 1.0f && baseCover > 0.0f) {
                    /* the side: in shadow under the chamfer, a little lighter at the foot (the case's light bouncing) */
                    const float h = cl((y - (std::sqrt(std::max(0.0f, R * R - x * x)) + topY)) / (footY - topY + 1e-4f));
                    const float side = alb * (0.42f + 0.10f * h - 0.12f * std::fabs(x / R)) * (1.0f + grain);
                    lum = lum * topCover + side * (1.0f - topCover);
                }
            }
            const float a = body + (1.0f - body) * shadow;
            if (a <= 0.002f) { bd.setPixelColour(px, py, juce::Colours::transparentBlack); continue; }
            const float k = body / a;
            const float tint = dark ? 1.0f : 1.01f;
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
    const float rad = std::min(w, h) * 0.11f, alb = toL(0.070f + (hashf(1, 1, seed) - 0.5f) * 0.008f);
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
            const float topEdge = (y > 0.0f && y < 1.6f && inside > 0.4f) ? (1.0f - y / 1.6f) * 0.06f : 0.0f;   /* the upper edge catching the light */
            const float lum = alb * (0.45f + 0.75f * diff) * (1.0f - dirt) * (1.0f + (hashf(px, py, seed + 7u) - 0.5f) * 0.12f) + spec + topEdge;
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
    for (int i = 3; i >= 1; --i) {   /* (a tight glow: the original's bars are crisp) */
        const float e = (float)i * 1.3f;
        g.setColour(c.withAlpha(0.035f * on * (4.0f - (float)i)));
        g.fillRoundedRectangle(bar.expanded(e, e * 0.8f), r + e);
    }
    g.setColour(c.withMultipliedBrightness(0.85f).withAlpha(on));
    g.fillRoundedRectangle(bar, r);
    g.setColour(c.interpolatedWith(juce::Colours::white, 0.65f).withAlpha(on));
    g.fillRoundedRectangle(bar.reduced(bar.getWidth() * 0.06f, bar.getHeight() * 0.28f), r * 0.6f);
}
} // namespace poly
