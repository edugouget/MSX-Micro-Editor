/*
 * EXEMPLO.C - bouncing ball on the MSX2 (SCREEN 5)
 * Build: sdcc -mz80 --code-loc 0x0106 --data-loc 0 exemplo.c
 */
#include <stdint.h>

#define VDP_DATA  0x98
#define VDP_CTRL  0x99
#define WIDTH     256
#define HEIGHT    212

typedef struct { int16_t x, y, dx, dy; uint8_t color; } ball_t;

static ball_t ball = { 128, 100, 3, -2, 15 };
static const char title[] = "MSX2 rules!\n";

__sfr __at VDP_CTRL vdp_ctrl;

/* move the ball and bounce on the screen borders */
void ball_step(ball_t *b)
{
    b->x += b->dx;
    b->y += b->dy;
    if (b->x < 0 || b->x >= WIDTH - 8) b->dx = -b->dx;
    if (b->y < 0 || b->y >= HEIGHT - 8) b->dy = -b->dy;
}

int main(void)
{
    uint16_t frames = 0;
    while (frames++ < 0x7FFF) {
        ball_step(&ball);
        if ((frames & 15) == 0) ball.color = (ball.color + 1) & 0x0F;
    }
    return 0;
}
