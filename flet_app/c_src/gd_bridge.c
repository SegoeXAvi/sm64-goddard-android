#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "goddard/gd_main.h"
#include "goddard/renderer.h"

extern void sw_renderer_bind_framebuffer(uint8_t *fb, int w, int h);
extern void sw_renderer_clear(uint8_t r, uint8_t g, uint8_t b);

static uint8_t *s_gd_pool = NULL;
static uint8_t *s_framebuffer = NULL;
static int s_width = 320;
static int s_height = 240;

extern struct GdControl gGdCtrl;

void gd_bridge_init(int width, int height) {
    s_width = width;
    s_height = height;
    if (!s_gd_pool) {
        s_gd_pool = (uint8_t *)malloc(0x200000);
    }
    if (!s_framebuffer) {
        s_framebuffer = (uint8_t *)calloc(width * height * 4, 1);
    }
    sw_renderer_bind_framebuffer(s_framebuffer, width, height);
    gdm_init(s_gd_pool, 0x200000);
    gdm_setup();
    gdm_maketestdl(0);
}

void gd_bridge_touch(float norm_x, float norm_y, int is_down, int freeze_pin, int rotate_mode) {
    int sx = (int)(norm_x * 320.0f);
    int sy = (int)(norm_y * 240.0f);
    if (rotate_mode && is_down) {
        gGdCtrl.stickXf = (norm_x - 0.5f) * 160.0f;
        gGdCtrl.stickYf = (0.5f - norm_y) * 160.0f;
        gGdCtrl.btnA = 0;
    } else {
        gGdCtrl.stickXf = 0.0f;
        gGdCtrl.stickYf = 0.0f;
        gGdCtrl.csrX = sx;
        gGdCtrl.csrY = sy;
        gGdCtrl.btnA = is_down ? 1 : 0;
    }
    gGdCtrl.trgR = freeze_pin ? 1 : 0;
}

void gd_bridge_step(void) {
    sw_renderer_clear(0, 0, 0);
    gdm_gettestdl(0);
}

const uint8_t* gd_bridge_get_framebuffer(void) {
    return s_framebuffer;
}
