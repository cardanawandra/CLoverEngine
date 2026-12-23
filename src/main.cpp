#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <math.h>

#include "Initializer.hpp"

static vec2i8 getDirection(u8 angle)
{
    vec2i8 d;
    u8 index = angle & 127;

    d = directionLut[index];

    if (angle >= 128) {
        d.x = (i8)-d.x;
        d.y = (i8)-d.y;
    }

    return d;
}

static i8 scaleComponent(i8 value, u8 speed)
{
    return scaleLut[(u8)(value + 127)][speed];
}

struct Bullet {
    u8 x, y;       /* logical 0..255 playfield */
    u8 angle;
    u8 speed;
    u8 active;
};

struct Enemy {
    u8 x, y;
    u8 hp;
    u8 active;
};

static Bullet bullets[MAX_BULLETS];
static Enemy enemies[MAX_ENEMIES];
static u8 playerX = 128, playerY = 220;
static u8 playerCooldown = 0;
static u8 enemyTimer = 0;
static u8 frameCounter = 0;
static u8 gameOver = 0;

static void spawnEnemy()
{
    u8 i;
    for (i=0; i<MAX_ENEMIES; ++i) if (!enemies[i].active) {
        enemies[i].active = 1;
        // WILL ECL POSITION
        enemies[i].x = (u8)(32 + (frameCounter * 37u) % 192u);
        enemies[i].y = 18;
        enemies[i].hp = 3;
        return;
    }
}

static void spawnBullet(u8 x, u8 y, u8 angle, u8 speed)
{
    u8 i;

    for (i = 0; i < MAX_BULLETS; ++i) {
        if (!bullets[i].active) {
            bullets[i].x = x;
            bullets[i].y = y;
            bullets[i].angle = angle;
            bullets[i].speed = speed;
            bullets[i].active = 1;
            return;
        }
    }
}

static u8 angleTo(i8 dx, i8 dy)
{
    return angleLut[dy + 255][dx + 255];
}

static void firePlayer()
{
    spawnBullet(playerX, playerY, 192, 7);
}

// i fucked up, it's should be simple like
// dx = playerX - e.x
// dy = playerY - e.y
// then spawnBullet
// but hey, it's 8bit, so it's win
static void fireEnemy(const Enemy& e)
{
    u8 dx = playerX > e.x
        ? playerX - e.x
        : e.x - playerX;

    u8 dy = playerY > e.y
        ? playerY - e.y
        : e.y - playerY;

    // clamp
    if (dx > 127) dx = 127;
    if (dy > 127) dy = 127;

    if (playerX < e.x) dx = (u8)(-dx);
    if (playerY < e.y) dy = (u8)(-dy);

    spawnBullet(e.x, e.y,
        angleTo((i8)dx, (i8)dy), 2);
}

static void updateGame()
{
    u8 i, j;
    u8 focused;

    ++frameCounter;

    focused = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

    // Player movement, will compatslop later
    {
        u8 speed = focused ? 1 : 2;

        if (GetAsyncKeyState(VK_LEFT) & 0x8000)
            playerX = playerX - speed;

        if (GetAsyncKeyState(VK_RIGHT) & 0x8000)
            playerX = playerX + speed;

        if (GetAsyncKeyState(VK_UP) & 0x8000)
            playerY = playerY - speed;

        if (GetAsyncKeyState(VK_DOWN) & 0x8000)
            playerY = playerY + speed;
    }

    // FULL arcade screen
    if (playerX < 8) playerX = 8;
    if (playerX > 247) playerX = 247;
    if (playerY < 8) playerY = 8;
    if (playerY > 247) playerY = 247;

    // Continuous player shooting?
    if (playerCooldown)
        --playerCooldown;

    if ((GetAsyncKeyState('Z') & 0x8000) && !playerCooldown) {
        firePlayer();
        playerCooldown = focused ? 5 : 8;
    }

    // Spawn enemies (will ECL later)
    if (++enemyTimer >= 45) {
        enemyTimer = 0;
        spawnEnemy();
    }

    for (i = 0; i < MAX_ENEMIES; ++i) {
        if (!enemies[i].active)
            continue;

        if ((frameCounter + i * 13) % 55 == 0)
            fireEnemy(enemies[i]);

        enemies[i].y = enemies[i].y + 1;

        if (enemies[i].y > 250)
            enemies[i].active = 0;
    }

    // Update bullets (will ECL later)
    for (i = 0; i < MAX_BULLETS; ++i) {
        Bullet& b = bullets[i];
        vec2i8 d;
        i8 dx, dy;
        u8 nx, ny;

        if (!b.active)
            continue;

        d = getDirection(b.angle);
        b.angle+=2;

        dx = scaleComponent(d.x, b.speed);
        dy = scaleComponent(d.y, b.speed);

        /* Check boundaries before converting to u8. */
        if ((dx < 0 && b.x < (u8)(-dx + 2)) ||
            (dx > 0 && b.x > (u8)(253 - dx)) ||
            (dy < 0 && b.y < (u8)(-dy + 2)) ||
            (dy > 0 && b.y > (u8)(253 - dy))) {
            b.active = 0;
            continue;
        }

        nx = (u8)(b.x + dx);
        ny = (u8)(b.y + dy);

        b.x = nx;
        b.y = ny;
    }

    // CalcDamage enemy
    for (i = 0; i < MAX_BULLETS; ++i) {
        u8 dx, dy;

        if (!bullets[i].active || bullets[i].speed != 7)
            continue;

        for (j = 0; j < MAX_ENEMIES; ++j) {
            if (!enemies[j].active)
                continue;

            dx = bullets[i].x > enemies[j].x
                ? bullets[i].x - enemies[j].x
                : enemies[j].x - bullets[i].x;

            dy = bullets[i].y > enemies[j].y
                ? bullets[i].y - enemies[j].y
                : enemies[j].y - bullets[i].y;

            if (dx <= 9 && dy <= 9 &&
                dx * dx + dy * dy < 100) {
                bullets[i].active = 0;

                if (enemies[j].hp)
                    --enemies[j].hp;

                if (!enemies[j].hp)
                    enemies[j].active = 0;

                break;
            }
        }
    }

    // CalcDamage player
    for (i = 0; i < MAX_BULLETS; ++i) {
        u8 dx, dy;

        if (!bullets[i].active || bullets[i].speed != 2)
            continue;

        dx = bullets[i].x > playerX
            ? bullets[i].x - playerX
            : playerX - bullets[i].x;

        dy = bullets[i].y > playerY
            ? bullets[i].y - playerY
            : playerY - bullets[i].y;

        if (dx <= 4 && dy <= 4 &&
            dx * dx + dy * dy < 25)
            gameOver = 1;
    }
}

// RENDERER (will compatslop)
#include "Renderer.hpp"