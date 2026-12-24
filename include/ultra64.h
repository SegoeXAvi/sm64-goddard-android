#ifndef _ULTRA64_H_
#define _ULTRA64_H_
#include <stdint.h>
#include <stddef.h>
#include <math.h>

typedef int8_t   s8;
typedef uint8_t  u8;
typedef int16_t  s16;
typedef uint16_t u16;
typedef int32_t  s32;
typedef uint32_t u32;
typedef int64_t  s64;
typedef uint64_t u64;
typedef volatile uint8_t  vu8;
typedef volatile uint16_t vu16;
typedef volatile uint32_t vu32;
typedef volatile uint64_t vu64;
typedef volatile int8_t   vs8;
typedef volatile int16_t  vs16;
typedef volatile int32_t  vs32;
typedef volatile int64_t  vs64;
typedef float  f32;
typedef double f64;
typedef u8 Texture;
typedef void *OSMesg;
typedef struct { int dummy; } OSMesgQueue;
typedef s32 OSPri;
typedef u64 OSTime;
typedef struct { int dummy; } OSTimer;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef NULL
#define NULL ((void *)0)
#endif

typedef union {
    struct { u32 w0; u32 w1; } words;
    long long int force_structure_alignment;
} Gfx;

typedef struct {
    s16 ob[3];
    u16 flag;
    s16 tc[2];
    u8  cn[4];
} Vtx_t;

typedef struct {
    s16 ob[3];
    u16 flag;
    s16 tc[2];
    s8  n[3];
    u8  a;
} Vtx_tn;

typedef union {
    Vtx_t  v;
    Vtx_tn n;
    long long int force_structure_alignment;
} Vtx;

typedef float Mtx_t[4][4];
typedef union {
    Mtx_t m;
    long long int force_structure_alignment;
} Mtx;

typedef struct {
    u8 col[3]; u8 pad1;
    u8 colc[3]; u8 pad2;
    s8 dir[3]; u8 pad3;
} Light_t;

typedef union {
    Light_t l;
    long long int force_structure_alignment;
} Light;

typedef struct {
    u8 col[3]; u8 pad1;
    u8 colc[3]; u8 pad2;
} Ambient_t;

typedef union {
    Ambient_t l;
    long long int force_structure_alignment;
} Ambient;

typedef struct {
    Ambient a;
    Light   l[7];
} Lightsn;

typedef struct {
    Ambient a;
    Light   l[1];
} Lights1;

typedef struct {
    Ambient a;
    Light   l[4];
} Lights4;

typedef struct {
    Light l[2];
} LookAt;

typedef struct {
    s16 vscale[4];
    s16 vtrans[4];
} Vp_t;

typedef union {
    Vp_t vp;
    long long int force_structure_alignment;
} Vp;

typedef struct {
    u16 x1, y1, x2, y2;
} Hilite_t;

typedef union {
    Hilite_t h;
    long long int force_structure_alignment;
} Hilite;

#define NUMLIGHTS_1 1
#define NUMLIGHTS_2 2
#define G_MTX_MODELVIEW  0x00
#define G_MTX_PROJECTION 0x04
#define G_MTX_MUL        0x00
#define G_MTX_LOAD       0x02
#define G_MTX_NOPUSH     0x00
#define G_MTX_PUSH       0x01

#define gsSPEndDisplayList() {{ 0, 0 }}
#define gSPEndDisplayList(pkt) ((void)(pkt))

static inline void guPerspectiveF(float mf[4][4], u16 *perspNorm, float fovy, float aspect, float near, float far, float scale) {
    (void)perspNorm;
    float cot = 1.0f / tanf(fovy * 3.14159265f / 360.0f);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) mf[i][j] = 0.0f;
    mf[0][0] = (cot / aspect) * scale;
    mf[1][1] = cot * scale;
    mf[2][2] = ((near + far) / (near - far)) * scale;
    mf[2][3] = -1.0f * scale;
    mf[3][2] = ((2.0f * near * far) / (near - far)) * scale;
}
static inline void guPerspective(Mtx *m, u16 *perspNorm, float fovy, float aspect, float near, float far, float scale) {
    guPerspectiveF(m->m, perspNorm, fovy, aspect, near, far, scale);
}
static inline void guOrthoF(float mf[4][4], float l, float r, float b, float t, float n, float f, float scale) {
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) mf[i][j] = 0.0f;
    mf[0][0] = (2.0f / (r - l)) * scale;
    mf[1][1] = (2.0f / (t - b)) * scale;
    mf[2][2] = (-2.0f / (f - n)) * scale;
    mf[3][0] = (-(r + l) / (r - l)) * scale;
    mf[3][1] = (-(t + b) / (t - b)) * scale;
    mf[3][2] = (-(f + n) / (f - n)) * scale;
    mf[3][3] = 1.0f * scale;
}
static inline void guOrtho(Mtx *m, float l, float r, float b, float t, float n, float f, float scale) {
    guOrthoF(m->m, l, r, b, t, n, f, scale);
}
static inline void guMtxIdentF(float mf[4][4]) {
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) mf[i][j] = (i == j) ? 1.0f : 0.0f;
}
static inline void guMtxIdent(Mtx *m) {
    guMtxIdentF(m->m);
}
#endif
