#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("War of the Knights", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define MAP_W 40
#define MAP_H 18
#define ENEMY_COUNT 8

typedef struct {
    int x, y;
    int hp;
    int alive;
    int cooldown;
} Enemy;

static char map[MAP_H][MAP_W + 1];
static Enemy enemies[ENEMY_COUNT];
static int playerX = MAP_W / 2;
static int playerY = MAP_H / 2;
static int playerHP = 100;
static int kills = 0;
static int heavySword = 0;
static int frameCount = 0;
static int dodgeFrames = 0;
static int attackFlash = 0;
static int paused = 0;
static unsigned int oldButtons = 0;
static SceCtrlData pad;

static int clampi(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void spawnEnemies(void) {
    int i;
    for (i = 0; i < ENEMY_COUNT; ++i) {
        enemies[i].x = 2 + rand() % (MAP_W - 4);
        enemies[i].y = 2 + rand() % (MAP_H - 4);
        if (abs(enemies[i].x - playerX) < 5 &&
            abs(enemies[i].y - playerY) < 4) {
            enemies[i].x = 2;
            enemies[i].y = 2 + i;
        }
        enemies[i].hp = 3;
        enemies[i].alive = 1;
        enemies[i].cooldown = rand() % 20;
    }
}

static void drawGame(void) {
    int x, y, i;
    char line[MAP_W + 1];

    for (y = 0; y < MAP_H; ++y) {
        for (x = 0; x < MAP_W; ++x) {
            char c = '.';
            if (y == 0 || y == MAP_H - 1 || x == 0 || x == MAP_W - 1)
                c = '#';
            if ((x == 7 || x == 20 || x == 32) && y == 5)
                c = '+';
            if ((x == 7 || x == 20 || x == 32) && y == 6)
                c = 'A' + (x == 7 ? 0 : (x == 20 ? 1 : 2));
            map[y][x] = c;
        }
        map[y][MAP_W] = '\0';
    }

    for (i = 0; i < ENEMY_COUNT; ++i) {
        if (enemies[i].alive)
            map[enemies[i].y][enemies[i].x] = 'E';
    }

    map[playerY][playerX] = '@';

    pspDebugScreenClear();
    pspDebugScreenSetTextColor(0xFFFFD080);
    pspDebugScreenSetXY(0, 0);
    pspDebugScreenPrintf(" WAR OF THE KNIGHTS - PSP");

    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenSetXY(0, 1);
    pspDebugScreenPrintf(" VIDA: %3d   BAJAS: %d   ARMA: %s",
        playerHP, kills, heavySword ? "MANDOBLE" : "ESPADA");

    pspDebugScreenSetXY(0, 2);
    pspDebugScreenPrintf(" ZONAS: A  B  C       @ Caballero   E Enemigo");
