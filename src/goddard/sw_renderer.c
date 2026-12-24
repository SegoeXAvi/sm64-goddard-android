#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "PR/ultratypes.h"
#include "PR/gbi.h"
#include "gd_types.h"
#include "gd_main.h"
#include "renderer.h"

static uint8_t *s_fb = NULL;
static float   *s_zbuf = NULL;
static int      s_w = 320;
static int      s_h = 240;

void sw_renderer_bind_framebuffer(uint8_t *fb, int w, int h) {
    s_fb = fb;
    s_w = w;
    s_h = h;
    if (s_zbuf) free(s_zbuf);
    s_zbuf = (float *)malloc(sizeof(float) * w * h);
}

void sw_renderer_clear(uint8_t r, uint8_t g, uint8_t b) {
    if (!s_fb || !s_zbuf) return;
    int count = s_w * s_h;
    for (int i = 0; i < count; i++) {
        s_fb[i * 4 + 0] = r;
        s_fb[i * 4 + 1] = g;
        s_fb[i * 4 + 2] = b;
        s_fb[i * 4 + 3] = 255;
        s_zbuf[i] = 1e9f;
    }
}

static inline float edge_fn(float ax, float ay, float bx, float by, float cx, float cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

void sw_renderer_draw_tri(
    float x0, float y0, float z0, uint8_t r0, uint8_t g0, uint8_t b0,
    float x1, float y1, float z1, uint8_t r1, uint8_t g1, uint8_t b1,
    float x2, float y2, float z2, uint8_t r2, uint8_t g2, uint8_t b2
) {
    if (!s_fb || !s_zbuf) return;
    float area = edge_fn(x0, y0, x1, y1, x2, y2);
    if (fabsf(area) < 1e-4f) return;
    if (area < 0.0f) {
        float tx = x1, ty = y1, tz = z1;
        uint8_t tr = r1, tg = g1, tb = b1;
        x1 = x2; y1 = y2; z1 = z2; r1 = r2; g1 = g2; b1 = b2;
        x2 = tx; y2 = ty; z2 = tz; r2 = tr; g2 = tg; b2 = tb;
        area = -area;
    }

    int minX = (int)fmaxf(0.0f, floorf(fminf(x0, fminf(x1, x2))));
    int maxX = (int)fminf((float)(s_w - 1), ceilf(fmaxf(x0, fmaxf(x1, x2))));
    int minY = (int)fmaxf(0.0f, floorf(fminf(y0, fminf(y1, y2))));
    int maxY = (int)fminf((float)(s_h - 1), ceilf(fmaxf(y0, fmaxf(y1, y2))));

    float inv_area = 1.0f / area;
    for (int py = minY; py <= maxY; py++) {
        float cy = py + 0.5f;
        for (int px = minX; px <= maxX; px++) {
            float cx = px + 0.5f;
            float w0 = edge_fn(x1, y1, x2, y2, cx, cy);
            float w1 = edge_fn(x2, y2, x0, y0, cx, cy);
            float w2 = edge_fn(x0, y0, x1, y1, cx, cy);
            if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) {
                w0 *= inv_area;
                w1 *= inv_area;
                w2 *= inv_area;
                float z = w0 * z0 + w1 * z1 + w2 * z2;
                int idx = py * s_w + px;
                if (z < s_zbuf[idx]) {
                    s_zbuf[idx] = z;
                    s_fb[idx * 4 + 0] = (uint8_t)(w0 * r0 + w1 * r1 + w2 * r2);
                    s_fb[idx * 4 + 1] = (uint8_t)(w0 * g0 + w1 * g1 + w2 * g2);
                    s_fb[idx * 4 + 2] = (uint8_t)(w0 * b0 + w1 * b1 + w2 * b2);
                    s_fb[idx * 4 + 3] = 255;
                }
            }
        }
    }
}

void play_sound(s32 soundBits, f32 *pos) {
    (void)soundBits;
    (void)pos;
}
