#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <math.h>

#include "Initializer.hpp"
#include "ECLoverOP.hpp"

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
    u8 phase[8]; /* forgot */
    u8 currentPhase;
    u8 tickPhase;
    u8 currentTick;
    boolean fromPlayer; /* boolean btw */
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

static u8 angleTo(i8 dx, i8 dy)
{
    return angleLut[dy + 255][dx + 255];
}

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

static u8 phaseSelector = 0;

static void spawnBullet(u8 x, u8 y, u8 angle, u8 speed, boolean fromPlayer)
{
    u8 i;

    for (i = 0; i < MAX_BULLETS; ++i) {
        if (!bullets[i].active) {
            bullets[i].x = x;
            bullets[i].y = y;
            bullets[i].angle = angle;
            bullets[i].speed = speed;
            bullets[i].active = 1;
            bullets[i].fromPlayer = fromPlayer;
            bullets[i].currentTick = 0;
            bullets[i].currentPhase = 0;

            // playground this thing ECL
            bullets[i].tickPhase = 20;
            bullets[i].phase[0]=ECLOVER_HOMING;
            bullets[i].phase[1]=ECLOVER_ROTATE_LEFT_3;
            bullets[i].phase[2]=ECLOVER_ROTATE_RIGHT_3;
            bullets[i].phase[3]=ECLOVER_REPEAT;
            bullets[i].phase[4]=ECLOVER_REPEAT;
            bullets[i].phase[5]=ECLOVER_REPEAT;
            bullets[i].phase[6]=ECLOVER_REPEAT;
            bullets[i].phase[7]=ECLOVER_REPEAT;

            // bullets[i].phase[0]=ECLOVER_HOMING;
            // bullets[i].phase[1]=ECLOVER_REPEAT;
            // bullets[i].phase[2]=ECLOVER_REPEAT;
            // bullets[i].phase[3]=ECLOVER_REPEAT;
            // bullets[i].phase[4]=ECLOVER_REPEAT;
            // bullets[i].phase[5]=ECLOVER_REPEAT;
            // bullets[i].phase[6]=ECLOVER_REPEAT;
            // bullets[i].phase[7]=ECLOVER_REPEAT;

            return;
        }
    }
}

// ECL typeshi
static void ECLoverBullet(Bullet *b){
    u8 dx,dy;
    if(b->phase[b->currentPhase] == ECLOVER_STAY){
        return;
    }
    switch(b->phase[b->currentPhase]){
        // ASSPULL
        case ECLOVER_ROTATE_RIGHT_1: 
            b->angle++;
            break;
        case ECLOVER_ROTATE_RIGHT_2: 
            b->angle+=2;
            break;
        case ECLOVER_ROTATE_RIGHT_3: 
            b->angle+=3;
            break;
        case ECLOVER_ROTATE_RIGHT_4: 
            b->angle+=4;
            break;
        case ECLOVER_ROTATE_RIGHT_5: 
            b->angle+=5;
            break;
        case ECLOVER_ROTATE_LEFT_1: 
            b->angle--;
            break;
        case ECLOVER_ROTATE_LEFT_2: 
            b->angle-=2;
            break;
        case ECLOVER_ROTATE_LEFT_3: 
            b->angle-=3;
            break;
        case ECLOVER_ROTATE_LEFT_4: 
            b->angle-=4;
            break;
        case ECLOVER_ROTATE_LEFT_5: 
            b->angle-=5;
            break;
        case ECLOVER_HOMING:
            dx = playerX > b->x
                ? playerX - b->x
                : b->x - playerX;

            dy = playerY > b->y
                ? playerY - b->y
                : b->y - playerY;

            // clamp
            if (dx > 127) dx = 127;
            if (dy > 127) dy = 127;

            if (playerX < b->x) dx = (u8)(-dx);
            if (playerY < b->y) dy = (u8)(-dy);
            b->angle = angleTo((i8)dx, (i8)dy);
            break;
        case ECLOVER_DELETE:
            b->active=0;
            break;
        default:
            break;
    }
    b->currentTick++;
    if(b->currentTick==b->tickPhase){
        b->currentPhase++;
        b->currentTick=0;
        if(b->phase[b->currentPhase] == ECLOVER_REPEAT || b->currentPhase==8){
            b->currentPhase=0;
        }
    }
    return;
}

static void firePlayer()
{
    spawnBullet(playerX, playerY, 192, 7, BOOLEAN_TRUE);
}

// i fucked up, it's should be simple like
// dx = playerX - e.x
// dy = playerY - e.y
// then spawnBullet
// but hey, it's 8bit, so it's win
static void fireEnemy(const Enemy& e)
{
    // ECLoverEnemy later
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

    spawnBullet(e.x, e.y, angleTo((i8)dx, (i8)dy), 2, BOOLEAN_FALSE);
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

    if ((GetAsyncKeyState('A') & 0x8000) && !playerCooldown) {
        phaseSelector--;
    }
    if ((GetAsyncKeyState('S') & 0x8000) && !playerCooldown) {
        phaseSelector++;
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

    // Update bullets
    for (i = 0; i < MAX_BULLETS; ++i) {
        Bullet& b = bullets[i];
        vec2i8 d;
        i8 dx, dy;
        u8 nx, ny;

        if (!b.active)
            continue;

        d = getDirection(b.angle);
        dx = scaleComponent(d.x, b.speed);
        dy = scaleComponent(d.y, b.speed);

        ECLoverBullet(&b); // funny, this engine is called CLoverEngine, but it's ECL over Bullet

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

        if(b.fromPlayer == BOOLEAN_TRUE){
            // CalcDamage enemy
            for (j = 0; j < MAX_ENEMIES; ++j) {
                if (!enemies[j].active)
                    continue;

                dx = b.x > enemies[j].x
                    ? b.x - enemies[j].x
                    : enemies[j].x - b.x;

                dy = b.y > enemies[j].y
                    ? b.y - enemies[j].y
                    : enemies[j].y - b.y;

                if (dx <= 9 && dy <= 9 &&
                    dx * dx + dy * dy < 100) {
                    b.active = 0;

                    if (enemies[j].hp)
                        --enemies[j].hp;

                    if (!enemies[j].hp)
                        enemies[j].active = 0;

                    break;
                }
            }
        } else {
            // CalcDamage player
            dx = b.x > playerX
                ? b.x - playerX
                : playerX - b.x;

            dy = b.y > playerY
                ? b.y - playerY
                : playerY - b.y;

            if (dx <= 4 && dy <= 4 &&
                dx * dx + dy * dy < 25){
                b.active = 0;
                // gameOver = 1;
            }
        }
    }
}

// RENDERER (will compatslop)
#include "Renderer.hpp"