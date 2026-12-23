typedef unsigned char u8;
typedef signed char i8;
typedef struct { i8 x, y; } vec2i8;
typedef u8 boolean;
#define BOOLEAN_TRUE 1
#define BOOLEAN_FALSE 0

static vec2i8 directionLut[128];
static u8 angleLut[511][511];
static i8 scaleLut[255][5]; // <= doesn't go beyond 4

#define PI 3.14159265358979323846f
static const int W = 255;
static const int H = 255;
static const int MAX_BULLETS = 220;
static const int MAX_ENEMIES = 12;

static void initTrigTables()
{
    int i;
    float angle;

    for (i = 0; i < 128; ++i) {
        angle = i * 2.0f * PI / 256.0f;

        directionLut[i].x = (i8)(cos(angle) * 127.0f);
        directionLut[i].y = (i8)(sin(angle) * 127.0f);
    }
}

static void initAngleLut()
{
    int dx, dy;

    for (dy = -255; dy <= 255; ++dy) {
        for (dx = -255; dx <= 255; ++dx) {
            float a = atan2f((float)dy, (float)dx);

            if (a < 0)
                a += 2.0 * PI;

            angleLut[dy + 255][dx + 255] =
                (u8)(a * (256.0 / (2.0 * PI)) + 0.5);
        }
    }
}

static void initScaleLut()
{
    int v, s;
    int result;

    for (v = -127; v <= 127; ++v) {
        for (s = 0; s <= 4; ++s) {
            if (v < 0)
                result = -((-v * s + 63) / 127);
            else
                result = (v * s + 63) / 127;

            scaleLut[v + 127][s] = (i8)result;
        }
    }
}
static void initTables()
{
    initTrigTables();
    initAngleLut();
    initScaleLut();
}