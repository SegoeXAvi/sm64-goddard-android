#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ultra64.h"
#include "gd_types.h"
#include "gd_main.h"
#include "gd_memory.h"
#include "objects.h"
#include "renderer.h"

extern struct ObjView *gGdViews;
extern void draw_shape(struct ObjShape *shape);

static uint8_t *s_fb = NULL;
static float   *s_zbuf = NULL;
static int      s_w = 320;
static int      s_h = 240;

static float    s_mvp[4][4];
static float    s_modelview[4][4];
static float    s_proj[4][4];
static struct GdColour s_cur_color = { 1.0f, 1.0f, 1.0f };
static struct GdVec3f  s_light_dir = { 0.3f, 0.6f, 0.8f };
static u32      s_alloc_dl_id = 1;

void sw_renderer_bind_framebuffer(uint8_t *fb, int w, int h) {
    s_fb = fb;
    s_w = w;
    s_h = h;
    if (s_zbuf) free(s_zbuf);
    s_zbuf = (float *)malloc(sizeof(float) * w * h);
    guMtxIdentF(s_modelview);
    guMtxIdentF(s_proj);
    guMtxIdentF(s_mvp);
}

void sw_renderer_clear(uint8_t r, uint8_t g, uint8_t b) {
    int i, count;
    if (!s_fb || !s_zbuf) return;
    count = s_w * s_h;
    for (i = 0; i < count; i++) {
        s_fb[i * 4 + 0] = r;
        s_fb[i * 4 + 1] = g;
        s_fb[i * 4 + 2] = b;
        s_fb[i * 4 + 3] = 255;
        s_zbuf[i] = 1e9f;
    }
}

static void update_mvp(void) {
    int i, j, k;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            s_mvp[i][j] = 0.0f;
            for (k = 0; k < 4; k++) {
                s_mvp[i][j] += s_modelview[i][k] * s_proj[k][j];
            }
        }
    }
}

static float edge_fn(float ax, float ay, float bx, float by, float cx, float cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

void sw_renderer_draw_tri(
    float x0, float y0, float z0, uint8_t r0, uint8_t g0, uint8_t b0,
    float x1, float y1, float z1, uint8_t r1, uint8_t g1, uint8_t b1,
    float x2, float y2, float z2, uint8_t r2, uint8_t g2, uint8_t b2
) {
    float area, inv_area;
    int minX, maxX, minY, maxY, py, px;
    if (!s_fb || !s_zbuf) return;
    area = edge_fn(x0, y0, x1, y1, x2, y2);
    if (fabsf(area) < 1e-4f) return;
    if (area < 0.0f) {
        float tx = x1, ty = y1, tz = z1;
        uint8_t tr = r1, tg = g1, tb = b1;
        x1 = x2; y1 = y2; z1 = z2; r1 = r2; g1 = g2; b1 = b2;
        x2 = tx; y2 = ty; z2 = tz; r2 = tr; g2 = tg; b2 = tb;
        area = -area;
    }

    minX = (int)fmaxf(0.0f, floorf(fminf(x0, fminf(x1, x2))));
    maxX = (int)fminf((float)(s_w - 1), ceilf(fmaxf(x0, fmaxf(x1, x2))));
    minY = (int)fmaxf(0.0f, floorf(fminf(y0, fminf(y1, y2))));
    maxY = (int)fminf((float)(s_h - 1), ceilf(fmaxf(y0, fmaxf(y1, y2))));

    inv_area = 1.0f / area;
    for (py = minY; py <= maxY; py++) {
        float cy = py + 0.5f;
        for (px = minX; px <= maxX; px++) {
            float cx = px + 0.5f;
            float w0 = edge_fn(x1, y1, x2, y2, cx, cy);
            float w1 = edge_fn(x2, y2, x0, y0, cx, cy);
            float w2 = edge_fn(x0, y0, x1, y1, cx, cy);
            if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) {
                float z;
                int idx;
                w0 *= inv_area;
                w1 *= inv_area;
                w2 *= inv_area;
                z = w0 * z0 + w1 * z1 + w2 * z2;
                idx = py * s_w + px;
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

static void project_vertex(const struct GdVec3f *pos, const struct GdVec3f *norm,
                           float *sx, float *sy, float *sz,
                           uint8_t *cr, uint8_t *cg, uint8_t *cb) {
    float x = pos->x, y = pos->y, z = pos->z;
    float cx = x * s_mvp[0][0] + y * s_mvp[1][0] + z * s_mvp[2][0] + s_mvp[3][0];
    float cy = x * s_mvp[0][1] + y * s_mvp[1][1] + z * s_mvp[2][1] + s_mvp[3][1];
    float cz = x * s_mvp[0][2] + y * s_mvp[1][2] + z * s_mvp[2][2] + s_mvp[3][2];
    float cw = x * s_mvp[0][3] + y * s_mvp[1][3] + z * s_mvp[2][3] + s_mvp[3][3];
    float invw, ndcx, ndcy, shade, r, g, b;
    if (fabsf(cw) < 1e-5f) cw = (cw < 0.0f) ? -1e-5f : 1e-5f;
    invw = 1.0f / cw;
    ndcx = cx * invw;
    ndcy = cy * invw;
    *sx = (ndcx * 0.5f + 0.5f) * (float)s_w;
    *sy = (0.5f - ndcy * 0.5f) * (float)s_h;
    *sz = cz * invw;

    shade = 0.75f;
    if (norm) {
        float nx = norm->x * s_modelview[0][0] + norm->y * s_modelview[1][0] + norm->z * s_modelview[2][0];
        float ny = norm->x * s_modelview[0][1] + norm->y * s_modelview[1][1] + norm->z * s_modelview[2][1];
        float nz = norm->x * s_modelview[0][2] + norm->y * s_modelview[1][2] + norm->z * s_modelview[2][2];
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        if (len > 1e-5f) {
            float dot;
            nx /= len; ny /= len; nz /= len;
            dot = nx * s_light_dir.x + ny * s_light_dir.y + nz * s_light_dir.z;
            shade = 0.35f + 0.65f * fmaxf(0.0f, dot);
        }
    }
    r = fminf(1.0f, s_cur_color.r * shade);
    g = fminf(1.0f, s_cur_color.g * shade);
    b = fminf(1.0f, s_cur_color.b * shade);
    *cr = (uint8_t)(r * 255.0f);
    *cg = (uint8_t)(g * 255.0f);
    *cb = (uint8_t)(b * 255.0f);
}

u32 gd_new_view(struct ObjView *view) { (void)view; return s_alloc_dl_id++; }
void gd_draw_rect(f32 ulx, f32 uly, f32 lrx, f32 lry) {
    sw_renderer_draw_tri(ulx, uly, 0.0f, 255, 255, 255, lrx, uly, 0.0f, 255, 255, 255, lrx, lry, 0.0f, 255, 255, 255);
    sw_renderer_draw_tri(ulx, uly, 0.0f, 255, 255, 255, lrx, lry, 0.0f, 255, 255, 255, ulx, lry, 0.0f, 255, 255, 255);
}
void gd_draw_border_rect(f32 ulx, f32 uly, f32 lrx, f32 lry) { (void)ulx; (void)uly; (void)lrx; (void)lry; }
void gd_set_colour(struct GdColour *colour) { if (colour) s_cur_color = *colour; }
void gd_set_palette(struct GdColour *colours) { (void)colours; }
void set_light_id(s32 id) { (void)id; }
void set_light_num(s32 num) { (void)num; }
void create_light(struct GdColour *colour, struct GdVec3f *dir, s32 id) {
    (void)colour; (void)id;
    if (dir) s_light_dir = *dir;
}
void add_tri_to_dl(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
    struct GdVec3f p0 = {x1, y1, z1}, p1 = {x2, y2, z2}, p2 = {x3, y3, z3};
    float sx0, sy0, sz0, sx1, sy1, sz1, sx2, sy2, sz2;
    uint8_t r0, g0, b0, r1, g1, b1, r2, g2, b2;
    project_vertex(&p0, NULL, &sx0, &sy0, &sz0, &r0, &g0, &b0);
    project_vertex(&p1, NULL, &sx1, &sy1, &sz1, &r1, &g1, &b1);
    project_vertex(&p2, NULL, &sx2, &sy2, &sz2, &r2, &g2, &b2);
    sw_renderer_draw_tri(sx0, sy0, sz0, r0, g0, b0, sx1, sy1, sz1, r1, g1, b1, sx2, sy2, sz2, r2, g2, b2);
}
void func_8019F258(f32 x, f32 y, f32 z) { (void)x; (void)y; (void)z; }
void func_8019F2C4(f32 arg0, s8 arg1) { (void)arg0; (void)arg1; }
void func_8019F318(struct ObjCamera *cam, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    (void)cam; (void)arg1; (void)arg2; (void)arg3; (void)arg4; (void)arg5; (void)arg6; (void)arg7;
}
void check_tri_display(s32 vtxcount) { (void)vtxcount; }
Vtx *make_vtx_if_new(f32 x, f32 y, f32 z, f32 alpha) { (void)x; (void)y; (void)z; (void)alpha; return NULL; }
void func_8019FEF0(void) {}
void add_obj_to_misc_list(struct GdObj *obj) { (void)obj; }
void gd_put_sprite(u16 *sprite, s32 x, s32 y, s32 w, s32 h) { (void)sprite; (void)x; (void)y; (void)w; (void)h; }
void gd_set_viewport(f32 x, f32 y, f32 w, f32 h) { (void)x; (void)y; (void)w; (void)h; }
void gd_set_persp(f32 fovy, f32 aspect, f32 near, f32 far) {
    guPerspectiveF(s_proj, NULL, fovy, aspect, near, far, 1.0f);
    update_mvp();
}
void gd_set_ortho(f32 l, f32 r, f32 b, f32 t, f32 n, f32 f) {
    guOrthoF(s_proj, l, r, b, t, n, f, 1.0f);
    update_mvp();
}
void gd_load_mtx(Mat4f *mtx) {
    if (mtx) memcpy(s_modelview, mtx, sizeof(float) * 16);
    update_mvp();
}
void gd_mult_mtx(Mat4f *mtx) {
    int i, j, k;
    float res[4][4];
    if (!mtx) return;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            res[i][j] = 0.0f;
            for (k = 0; k < 4; k++) {
                res[i][j] += (*mtx)[i][k] * s_modelview[k][j];
            }
        }
    }
    memcpy(s_modelview, res, sizeof(float) * 16);
    update_mvp();
}
void gd_push_mtx(void) {}
void gd_pop_mtx(void) {}
void gd_translate_mtx(f32 x, f32 y, f32 z) {
    Mat4f m;
    guMtxIdentF(m);
    m[3][0] = x; m[3][1] = y; m[3][2] = z;
    gd_mult_mtx(&m);
}
void gd_rot_2d_mtx(f32 deg) { (void)deg; }
void gd_scale_mtx(f32 x, f32 y, f32 z) {
    Mat4f m;
    guMtxIdentF(m);
    m[0][0] = x; m[1][1] = y; m[2][2] = z;
    gd_mult_mtx(&m);
}
void gd_set_ident_mtx(void) {
    guMtxIdentF(s_modelview);
    update_mvp();
}
void gd_init_controllers(void) {}
void func_801A43DC(struct GdObj *obj) { (void)obj; }
void gd_add_to_heap(void *addr, u32 size) { (void)addr; (void)size; }
void gdm_init(void *blockpool, u32 size) {
    gd_init_mem();
    gd_add_to_heap(blockpool, size);
    gd_init();
}
void gdm_setup(void) {
    static s16 s_pick_buf[2048];
    init_pick_buf(s_pick_buf, 2048);
    load_shapes2();
}
void update_view(struct ObjView *view);
void *gdm_gettestdl(s32 id) {
    (void)id;
    update_view(gGdViews);
    return NULL;
}
void gdm_maketestdl(s32 id) {
    if (id == 0) setup_view_macros();
}
void gd_vblank(void) {}
void gd_copy_p1_contpad(OSContPad *p1cont) { (void)p1cont; }
s32 gd_sfx_to_play(void) { return 0; }
void *gd_malloc_perm(u32 size) { return malloc(size); }
void *gd_malloc_temp(u32 size) { return malloc(size); }
void gd_free(void *ptr) { free(ptr); }
void draw_indexed_dl(s32 dlNum, s32 gfxIdx) { (void)dlNum; (void)gfxIdx; }
void branch_cur_dl_to_num(s32 dlNum) { (void)dlNum; }
void setup_stars(void) {}
void setup_timers(void) {}
void draw_shape_2d(struct ObjShape *shape, s32 flag, f32 x, f32 y, f32 z) {
    (void)shape; (void)flag; (void)x; (void)y; (void)z;
}
void draw_face(struct ObjFace *face) {
    s32 i;
    struct ObjVertex *v0;
    if (!face || face->vtxCount < 3) return;
    v0 = face->vertices[0];
    if (!v0) return;
    for (i = 1; i + 1 < face->vtxCount; i++) {
        struct ObjVertex *v1 = face->vertices[i];
        struct ObjVertex *v2 = face->vertices[i + 1];
        float sx0, sy0, sz0, sx1, sy1, sz1, sx2, sy2, sz2;
        uint8_t r0, g0, b0, r1, g1, b1, r2, g2, b2;
        if (!v1 || !v2) continue;
        project_vertex(&v0->pos, &v0->normal, &sx0, &sy0, &sz0, &r0, &g0, &b0);
        project_vertex(&v1->pos, &v1->normal, &sx1, &sy1, &sz1, &r1, &g1, &b1);
        project_vertex(&v2->pos, &v2->normal, &sx2, &sy2, &sz2, &r2, &g2, &b2);
        sw_renderer_draw_tri(sx0, sy0, sz0, r0, g0, b0,
                             sx1, sy1, sz1, r1, g1, b1,
                             sx2, sy2, sz2, r2, g2, b2);
    }
}
void draw_material(struct ObjMaterial *mtl) {
    if (mtl) s_cur_color = mtl->Kd;
}
void draw_label(struct ObjLabel *label) { (void)label; }
void draw_net(struct ObjNet *net) { (void)net; }
void draw_gadget(struct ObjGadget *gdg) { (void)gdg; }
void draw_camera(struct ObjCamera *cam) { (void)cam; }
void draw_light(struct ObjLight *light) {
    if (light) s_light_dir = light->pos;
}
void draw_particle(struct ObjParticle *ptc) { (void)ptc; }
void draw_bone(struct ObjBone *bone) { (void)bone; }
void draw_joint(struct ObjJoint *joint) { (void)joint; }
void draw_group(struct ObjGroup *grp) {
    if (!grp) return;
    apply_to_obj_types_in_group(OBJ_TYPE_ALL, (applyproc_t)draw_shape, grp);
}
void draw_plane(struct ObjPlane *plane) { (void)plane; }
void apply_obj_draw_fn(struct GdObj *obj) {
    if (!obj) return;
    switch (obj->type) {
        case OBJ_TYPE_FACES:     draw_face((struct ObjFace *)obj); break;
        case OBJ_TYPE_MATERIALS: draw_material((struct ObjMaterial *)obj); break;
        case OBJ_TYPE_LIGHTS:    draw_light((struct ObjLight *)obj); break;
        case OBJ_TYPE_GROUPS:    draw_group((struct ObjGroup *)obj); break;
        default: break;
    }
}
void create_gddl_for_shapes(struct ObjGroup *grp) { (void)grp; }
void map_face_materials(struct ObjGroup *faces, struct ObjGroup *mtls) { (void)faces; (void)mtls; }
void map_vertices(struct ObjGroup *faces, struct ObjGroup *verts) { (void)faces; (void)verts; }
void update_view(struct ObjView *view) {
    if (!view) return;
    if (view->components) {
        apply_to_obj_types_in_group(OBJ_TYPE_ALL, (applyproc_t)apply_obj_draw_fn, view->components);
    }
}
void play_sound(s32 soundBits, f32 *pos) { (void)soundBits; (void)pos; }
