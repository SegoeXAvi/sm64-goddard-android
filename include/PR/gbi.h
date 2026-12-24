#ifndef _GBI_H_
#define _GBI_H_
#include "ultratypes.h"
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
typedef long Mtx_t[4][4];
typedef union {
    Mtx_t m;
    long long int force_structure_alignment;
} Mtx;
typedef struct {
    u8 col[3];
    u8 pad1;
    u8 colc[3];
    u8 pad2;
    s8 dir[3];
    u8 pad3;
} Light_t;
typedef union {
    Light_t l;
    long long int force_structure_alignment;
} Light;
typedef struct {
    u8 col[3];
    u8 pad1;
    u8 colc[3];
    u8 pad2;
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
typedef u8 Texture;
#define G_MTX_MODELVIEW  0x00
#define G_MTX_PROJECTION 0x04
#define G_MTX_MUL        0x00
#define G_MTX_LOAD       0x02
#define G_MTX_NOPUSH     0x00
#define G_MTX_PUSH       0x01
#endif
