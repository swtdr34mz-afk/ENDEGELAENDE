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
            /* the desk lamp: a warm pool, strong near it and falling off across the case; where its light mirrors in the
               matte metal (close to it, up left) a broad soft sheen - patchy, as bead-blasting scatters it */
            const LampAt la = lampAt(x, y);
            const float broad = 0.52f + 0.72f * la.E + 0.0f * ly * lx;
            const V Ld = nrm({LX - x, LY - y, LH});
            const float hz = (Ld.z + 1.0f) / std::sqrt(Ld.x * Ld.x + Ld.y * Ld.y + (Ld.z + 1.0f) * (Ld.z + 1.0f));
            const float sheen = (std::pow(hz, 26.0f) * 0.55f + std::pow(hz, 8.0f) * 0.10f) * (0.55f + 0.45f * fbm(x * 0.012f + 9.0f, y * 0.012f, seed + 77u));
            const float cloud = (fbm(x * 0.010f, y * 0.010f, seed + 3u) - 0.5f) * 0.05f;      /* the anodising not quite even */
            const float sm = sstep(0.64f, 0.80f, fbm(x * 0.022f + 40.0f, y * 0.022f, seed + 41u)) * sstep(0.5f, 0.75f, vnoise(x * 0.09f, y * 0.09f, seed + 43u));
            const float grain = (hashf(px, py, seed + 19u) - 0.5f) * 0.22f + (vnoise(x * 5.0f, y * 5.0f, seed) - 0.5f) * 0.14f
                              + (vnoise(x * 1.3f, y * 1.3f, seed + 2u) - 0.5f) * 0.04f;
            const float grime = (1.0f - sstep(0.0f, 24.0f, dist)) * 0.10f;
            float k = (0.92f * broad + cloud + edgeLit) * (1.0f + grain * (1.0f - 0.6f * sm)) * (1.0f - grime) * (1.0f - 0.03f * sm);
            float r = base[0] * k, gg = base[1] * k, b = base[2] * k;
            /* the lamp's warmth (a halogen's yellow) where it falls, and its sheen on top */
            r *= 1.0f + 0.20f * la.E; gg *= 1.0f + 0.06f * la.E; b *= 1.0f - 0.16f * la.E;
            r += sheen * 0.30f; gg += sheen * 0.25f; b += sheen * 0.17f;
            const float speck = hashf(px, py, seed + 11u);
            if (speck < 0.0004f) { r *= 0.7f; gg *= 0.7f; b *= 0.7f; }
            /* a little dust: a fleck here and there (more toward the edges and corners), pale, lit by the lamp */
            {
                const int cx0 = (int)std::floor(x / 6.0f), cy0 = (int)std::floor(y / 6.0f);
                const float edgeBoost = 1.0f + 2.0f * (1.0f - sstep(0.0f, 90.0f, dist));
                for (int oy = -1; oy <= 1; ++oy)
                    for (int ox = -1; ox <= 1; ++ox) {
                        const int cxx = cx0 + ox, cyy = cy0 + oy;
                        if (hashf(cxx, cyy, seed + 123u) > 0.0065f * edgeBoost) continue;
                        const float fx = ((float)cxx + hashf(cxx, cyy, seed + 124u)) * 6.0f, fy = ((float)cyy + hashf(cxx, cyy, seed + 125u)) * 6.0f;
                        const float fr = 0.35f + 0.9f * hashf(cxx, cyy, seed + 126u) * hashf(cxx, cyy, seed + 127u);
                        const float dd = std::sqrt((x - fx) * (x - fx) + (y - fy) * (y - fy));
                        const float cov = cl((fr - dd) * sc + 0.5f) * (0.35f + 0.35f * hashf(cxx, cyy, seed + 128u));
                        if (cov <= 0.0f) continue;
                        const float dl = toL(0.46f) * (0.62f + 0.55f * la.E);
                        r = r * (1.0f - cov) + dl * 1.04f * cov; gg = gg * (1.0f - cov) + dl * cov; b = b * (1.0f - cov) + dl * 0.95f * cov;
                    }
            }
            const float a = cover;
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(toS(r), toS(gg), toS(b), a));
        }
    });
    /* a few dust hairs: fine pale fibres lying on the case, curling, each with a whisper of shadow away from the lamp */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(sc));
        juce::Random rnd((juce::int64)seed * 977 + 5);
        for (int i = 0; i < 16; ++i) {
            const float x0 = 30.0f + rnd.nextFloat() * (w - 60.0f), y0 = 20.0f + rnd.nextFloat() * (h - 40.0f);
            const float len = 7.0f + rnd.nextFloat() * 16.0f, a0 = rnd.nextFloat() * 6.2832f, bend = (rnd.nextFloat() - 0.5f) * 2.2f;
            juce::Path p;
            p.startNewSubPath(x0, y0);
            const float mx = x0 + std::cos(a0) * len * 0.5f - std::sin(a0) * bend * len * 0.25f, my = y0 + std::sin(a0) * len * 0.5f + std::cos(a0) * bend * len * 0.25f;
            const float a1 = a0 + bend * 0.9f;
            p.quadraticTo(mx, my, mx + std::cos(a1) * len * 0.5f, my + std::sin(a1) * len * 0.5f);
            const LampAt la = lampAt(x0, y0);
            const float wdt = 0.22f + rnd.nextFloat() * 0.18f;
            g.setColour(juce::Colours::black.withAlpha(0.16f + 0.14f * la.E));
            g.strokePath(p, juce::PathStrokeType(wdt * 1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(la.dx * 0.7f, la.dy * 0.7f));
            g.setColour(juce::Colour(0xffcfcac0).withAlpha(0.30f + 0.30f * la.E));
            g.strokePath(p, juce::PathStrokeType(wdt, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    return img;
}

/* ------------------------------------------------------------------------------------------------ a knob */
/* After the original's photos: a machined, bead-blasted cylinder - matte, no gloss, a fine sandy grain; the light a
   big softbox above and a little in front, so the top is evenly lit, a thin bright chamfer runs round its lower edge,
   the side shows below it in shadow, and the knob throws a long, very soft shadow down onto the case. */
int knobRenders = 0;   /* (counted for the paint check) */
juce::Image knob(float d, bool dark, bool dot_, juce::uint32 seed, float sc, float angle, juce::Point<float> at)
{
    ++knobRenders;
    const LampAt la = lampAt(at.x, at.y);
    const float ldx = la.dx, ldy = la.dy;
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
            /* (now from the desk lamp: away from it, longer the further the knob stands from it, softer and paler
               with the distance; it still fades out well inside the picture) */
            const float off = std::min(R * 0.55f * la.reach, R * 1.3f) + R * 0.12f;
            const float sx0 = x - ldx * off, sy0 = y - ldy * off;
            const float su = sx0 * ldx + sy0 * ldy, sw = -sx0 * ldy + sy0 * ldx;
            const float sd = std::sqrt(su * su * 0.55f + sw * sw * 0.90f);
            const float soft = (1.0f - sstep(R * 0.30f, R * (1.35f + 0.25f * std::min(2.0f, la.reach)), sd)) * (0.34f + 0.50f * la.E);
            const float cd = std::sqrt(x * x + (y - footY) * (y - footY));
            const float dirC = cl(0.15f + 0.85f * (x * ldx + (y - footY) * ldy) / (cd + 1e-4f));   /* (only on the side away from the lamp) */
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
                    const float face = std::cos(ang) * ldx + std::sin(ang) * ldy;   /* +1: the rim away from the lamp */
                    const float below = std::max(0.0f, -face * 0.7f + std::max(0.0f, std::sin(ang)) * 0.45f);   /* the rim toward the lamp catches it (and a little the front) */
                    const float upRight = std::max(0.0f, face);
                    float k = 0.90f - 0.07f * (x * ldx + ty0 * ldy) / R;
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
            /* the lamp: brighter and warmer near it */
            const float lampK = 0.66f + 0.52f * la.E;
            const float lr = lum * lampK * (1.0f + 0.16f * la.E), lg = lum * lampK * (1.0f + 0.04f * la.E), lb = lum * lampK * (1.0f - 0.14f * la.E) * (dark ? 1.0f : 1.01f);
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(toS(lr) * k, toS(lg) * k, toS(lb) * k, a));
        }
    });
    return img;
}

/* ------------------------------------------------------------------------------------------------ a rubber key */
juce::Image key(float w, float h, juce::uint32 seed, float sc, float pressed, juce::Point<float> at)
{
    const LampAt la = lampAt(at.x, at.y);
    const float lampK = 0.70f + 0.48f * la.E;
    const float M = KEY_MARGIN, TW = w + 2 * M, TH = h + 2 * M;
    const int W = (int)std::lround(TW * sc), H = (int)std::lround(TH * sc);
    auto img = newImage(W, H);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    const float rad = std::min(w, h) * 0.11f, alb = toL(0.070f + (hashf(1, 1, seed) - 0.5f) * 0.012f);
    const float wear = 0.3f + 0.7f * hashf(2, 3, seed);
    /* each key its own life: sat a hair turned and off-centre, polished where that key gets pressed, its grime, now and
       then a scratch or a nick in its edge */
    const float rot = (hashf(11, 12, seed) - 0.5f) * 0.020f, jx = (hashf(13, 14, seed) - 0.5f) * 0.7f, jy = (hashf(15, 16, seed) - 0.5f) * 0.6f;
    const float pcx = (hashf(17, 18, seed) - 0.5f) * 0.30f, pcy = (hashf(19, 20, seed) - 0.5f) * 0.25f, psz = 6.0f + 8.0f * hashf(21, 22, seed);
    const float grimeK = 0.12f + 0.35f * hashf(23, 24, seed);
    const int nScr = hashf(25, 26, seed) < 0.4f ? 1 + (hashf(27, 28, seed) < 0.3f ? 1 : 0) : 0;
    float scr[2][4] = {};
    for (int i = 0; i < nScr; ++i) {
        const float sa = hashf(30 + i, 31, seed) * 3.1416f, sl = 0.25f + 0.4f * hashf(32 + i, 33, seed);
        const float sx = w * (0.2f + 0.6f * hashf(34 + i, 35, seed)), sy = h * (0.2f + 0.6f * hashf(36 + i, 37, seed));
        scr[i][0] = sx; scr[i][1] = sy; scr[i][2] = std::cos(sa) * sl * w * 0.5f; scr[i][3] = std::sin(sa) * sl * w * 0.5f;
    }
    const bool nick = hashf(40, 41, seed) < 0.15f;
    const float nickA = hashf(42, 43, seed);
    const float cR = std::cos(rot), sR = std::sin(rot);
    dfui::parallelRows(H, [&](int py) {
        for (int px = 0; px < W; ++px) {
            const float x00 = ((float)px + 0.5f) / sc - M - jx - w * 0.5f, y00 = ((float)py + 0.5f) / sc - M - jy - pressed * 0.6f - h * 0.5f;
            const float x = x00 * cR + y00 * sR + w * 0.5f, y = -x00 * sR + y00 * cR + h * 0.5f;
            const float qx = std::max(std::max(rad - x, x - (w - rad)), 0.0f), qy = std::max(std::max(rad - y, y - (h - rad)), 0.0f);
            const float inside = (qx > 0 && qy > 0) ? rad - std::sqrt(qx * qx + qy * qy) : std::min(std::min(x, w - x), std::min(y, h - y));
            const float cover = cl(inside * sc + 0.5f);
            /* its shadow in the well: a dark rim below and right */
            const float sxq = x - la.dx * std::min(2.4f, 0.9f + 0.5f * la.reach), syq = y - la.dy * std::min(2.4f, 0.9f + 0.5f * la.reach);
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
            const float cx = x / w - 0.5f - pcx, cy = y / h - 0.55f - pcy;
            const float polish = std::exp(-(cx * cx + cy * cy) * psz) * wear;
            const float diff = std::max(0.0f, dot(n, LIGHT));
            const float spec = std::pow(std::max(0.0f, dot(n, HALF)), 14.0f) * (0.035f + 0.05f * polish);
            float dirt = (1.0f - cl(inside / 3.0f)) * (0.10f + grimeK) + (y > h * 0.7f ? (y - h * 0.7f) / (h * 0.3f) * grimeK * 0.25f : 0.0f);
            /* scratches: fine paler lines in the rubber */
            float scratch = 0.0f;
            for (int i = 0; i < nScr; ++i) {
                const float ax = x - scr[i][0], ay = y - scr[i][1], bx = scr[i][2], by = scr[i][3];
                const float tt = juce::jlimit(-1.0f, 1.0f, (ax * bx + ay * by) / (bx * bx + by * by + 1e-4f));
                const float ex = ax - bx * tt, ey = ay - by * tt;
                scratch = std::max(scratch, (1.0f - cl(std::sqrt(ex * ex + ey * ey) / 0.35f)) * (1.0f - std::fabs(tt)) * 0.5f);
            }
            /* a nick in the edge: a little bite of rubber gone */
            if (nick && inside < 1.6f) {
                const float nx = nickA < 0.5f ? w * (0.2f + nickA * 1.2f) : w, ny = nickA < 0.5f ? h : h * (0.2f + (nickA - 0.5f) * 1.2f);
                const float nd = std::sqrt((x - nx) * (x - nx) + (y - ny) * (y - ny));
                dirt -= (1.0f - cl(nd / 1.6f)) * 0.15f;
                scratch = std::max(scratch, (1.0f - cl(nd / 1.4f)) * 0.6f);
            }
            dirt = cl(dirt);
            const float topEdge = (y > 0.0f && y < 1.6f && inside > 0.4f) ? (1.0f - y / 1.6f) * 0.06f : 0.0f;   /* the upper edge catching the light */
            const float lum = alb * (0.45f + 0.75f * diff) * (1.0f - dirt) * (1.0f + (hashf(px, py, seed + 7u) - 0.5f) * 0.12f) * (1.0f + 0.25f * polish) + spec + topEdge + scratch * 0.022f;
            const float a = cover + (1.0f - cover) * shadow;
            const float lk = lum * lampK;
            const float v = toS(lk * (1.0f + 0.08f * la.E)) * cover / a, vg = toS(lk) * cover / a, vb = toS(lk * (1.0f - 0.06f * la.E)) * cover / a;
            bd.setPixelColour(px, py, juce::Colour::fromFloatRGBA(v, vg, vb * 1.02f, a));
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
