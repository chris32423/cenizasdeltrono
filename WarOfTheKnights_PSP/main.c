
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("War of the Knights PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define W 480
#define H 272
#define MAX_ENEMIES 12

typedef struct {
    unsigned int color;
    short x, y, z;
} Vertex;

typedef struct {
    float x, y;
    int hp, alive, cooldown;
} Enemy;

static unsigned int __attribute__((aligned(16))) list[262144];

static float px = 240, py = 136, hp = 100;
static int kills = 0, weapon = 0;
static int attackTimer = 0, dodgeTimer = 0;
static int running = 1, menu = 1, frame = 0;
static unsigned int oldButtons = 0;

static Enemy enemies[MAX_ENEMIES];
static SceCtrlData pad;

static void drawRect(float x1, float y1, float x2, float y2,
                     unsigned int color)
{
    Vertex *v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 2);

    v[0].color = color;
    v[0].x = (short)x1;
    v[0].y = (short)y1;
    v[0].z = 0;

    v[1].color = color;
    v[1].x = (short)x2;
    v[1].y = (short)y2;
    v[1].z = 0;

    sceGuDrawArray(
        GU_SPRITES,
        GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
        2, 0, v
    );
}

static float clampf(float v, float a, float b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static void spawnEnemies(void)
{
    int i;

    for (i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].x = 35 + (float)(rand() % 410);
        enemies[i].y = 35 + (float)(rand() % 202);
        enemies[i].hp = 30;
        enemies[i].alive = 1;
        enemies[i].cooldown = rand() % 50;
    }
}

static void initGu(void)
{
    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(GU_PSM_8888, (void *)0x00000, 512);
    sceGuDispBuffer(W, H, (void *)0x88000, 512);
    sceGuDepthBuffer((void *)0x110000, 512);

    sceGuOffset(2048 - W / 2, 2048 - H / 2);
    sceGuViewport(2048, 2048, W, H);

    sceGuDepthRange(65535, 0);

    sceGuScissor(0, 0, W, H);
    sceGuEnable(GU_SCISSOR_TEST);

    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_TEXTURE_2D);

    sceGuShadeModel(GU_FLAT);

    sceGuClearColor(0xff263b25);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void beginFrame(void)
{
    sceGuStart(GU_DIRECT, list);

    sceGuClearColor(0xff263b25);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
}

static void endFrame(void)
{
    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void updateGame(void)
{
    float dx = 0, dy = 0;
    float len, speed;
    float ex, ey, d;
    int i;

    sceCtrlReadBufferPositive(&pad, 1);

    unsigned int pressed = pad.Buttons & ~oldButtons;

    if (menu) {
        if (pressed & PSP_CTRL_CROSS) {
            menu = 0;
        }

        oldButtons = pad.Buttons;
        return;
    }

    if (pressed & PSP_CTRL_START) {
        menu = 1;
        oldButtons = pad.Buttons;
        return;
    }

    if (pad.Buttons & PSP_CTRL_LEFT) dx -= 1;
    if (pad.Buttons & PSP_CTRL_RIGHT) dx += 1;
    if (pad.Buttons & PSP_CTRL_UP) dy -= 1;
    if (pad.Buttons & PSP_CTRL_DOWN) dy += 1;

    if (pad.Lx < 110)
        dx -= (110 - pad.Lx) / 110.0f;

    if (pad.Lx > 145)
        dx += (pad.Lx - 145) / 110.0f;

    if (pad.Ly < 110)
        dy -= (110 - pad.Ly) / 110.0f;

    if (pad.Ly > 145)
        dy += (pad.Ly - 145) / 110.0f;

    len = sqrtf(dx * dx + dy * dy);

    if (len > 1) {
        dx /= len;
        dy /= len;
    }

    speed = (pad.Buttons & PSP_CTRL_RTRIGGER) ? 3.0f : 1.8f;

    if (dodgeTimer > 0) {
        speed = 5.0f;
        dodgeTimer--;
    }

    px = clampf(px + dx * speed, 12, 468);
    py = clampf(py + dy * speed, 28, 260);

    if ((pressed & PSP_CTRL_CIRCLE) && dodgeTimer == 0)
        dodgeTimer = 12;

    if (attackTimer > 0)
        attackTimer--;

    if ((pressed & PSP_CTRL_CROSS) && attackTimer == 0) {
        attackTimer = 18;

        for (i = 0; i < MAX_ENEMIES; i++) {
            if (!enemies[i].alive)
                continue;

            ex = enemies[i].x - px;
            ey = enemies[i].y - py;

            if (ex * ex + ey * ey <
                (weapon == 1 ? 58 * 58 : 43 * 43)) {

                enemies[i].hp -= weapon == 1 ? 24 : 16;

                if (enemies[i].hp <= 0) {
                    enemies[i].alive = 0;
                    kills++;
                }
            }
        }
    }

    if (pressed & PSP_CTRL_TRIANGLE)
        weapon = 1;

    if (pressed & PSP_CTRL_SQUARE)
        weapon = 0;

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive)
            continue;

        ex = px - enemies[i].x;
        ey = py - enemies[i].y;

        d = sqrtf(ex * ex + ey * ey);

        if (d > 1) {
            enemies[i].x += ex / d * 0.48f;
            enemies[i].y += ey / d * 0.48f;
        }

        if (d < 18 &&
            enemies[i].cooldown == 0 &&
            dodgeTimer == 0) {

            hp -= 4;
            enemies[i].cooldown = 55;
        }

        if (enemies[i].cooldown > 0)
            enemies[i].cooldown--;
    }

    if (hp <= 0) {
        hp = 100;
        kills = 0;
        spawnEnemies();
    }

    frame++;
    oldButtons = pad.Buttons;
}

static void renderGame(void)
{
    int i;

    beginFrame();

    /* Arena */
    drawRect(8, 24, 472, 264, 0xff354d30);
    drawRect(18, 34, 462, 254, 0xff53613b);

    /* Capture zones */
    drawRect(75, 75, 125, 125, 0xff9b3430);
    drawRect(215, 75, 265, 125, 0xff777777);
    drawRect(355, 75, 405, 125, 0xff285b9b);

    drawRect(96, 55, 103, 75, 0xffd9a441);
    drawRect(236, 55, 243, 75, 0xffd9a441);
    drawRect(376, 55, 383, 75, 0xffd9a441);

    /* Enemies */
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive)
            continue;

        drawRect(
            enemies[i].x - 6,
            enemies[i].y - 8,
            enemies[i].x + 6,
            enemies[i].y + 8,
            0xff2525a8
        );

        drawRect(
            enemies[i].x - 5,
            enemies[i].y - 10,
            enemies[i].x + 5,
            enemies[i].y - 7,
            0xffc0c0c0
        );
    }

    /* Player */
    drawRect(px - 6, py - 8, px + 6, py + 8, 0xffbd8a35);
    drawRect(px - 3, py - 12, px + 3, py - 7, 0xffd9c6a0);

    /* Sword attack */
    if (attackTimer > 10) {
        drawRect(
            px + 7, py - 3,
            px + 25, py + 3,
            0xffeeeeee
        );
    }

    /* Health bar */
    drawRect(12, 8, 112, 17, 0xff171717);

    drawRect(
        14, 10,
        14 + 96 * (hp / 100.0f),
        15,
        0xff2626d8
    );

    endFrame();
}

static void renderMenu(void)
{
    sceDebugScreenSetTextColor(0xffffffff);
    sceDebugScreenSetXY(8, 3);

    sceDebugScreenPrintf("WAR OF THE KNIGHTS");

    sceDebugScreenSetXY(5, 7);
    sceDebugScreenPrintf("X: START GAME");

    sceDebugScreenSetXY(5, 8);
    sceDebugScreenPrintf("ANALOG / D-PAD: MOVE");

    sceDebugScreenSetXY(5, 9);
    sceDebugScreenPrintf("O: DODGE     R: RUN");

    sceDebugScreenSetXY(5, 10);
    sceDebugScreenPrintf("TRIANGLE: HEAVY SWORD");

    sceDebugScreenSetXY(5, 11);
    sceDebugScreenPrintf("SQUARE: NORMAL SWORD");

    sceDebugScreenSetXY(5, 13);
    sceDebugScreenPrintf("START: PAUSE");

    sceCtrlReadBufferPositive(&pad, 1);
    sceDisplayWaitVblankStart();
}

int main(void)
{
    pspDebugScreenInit();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    srand(12345);

    initGu();
    spawnEnemies();

    while (running) {
        if (menu) {
            renderMenu();
            updateGame();
        } else {
            updateGame();
            renderGame();
        }
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
