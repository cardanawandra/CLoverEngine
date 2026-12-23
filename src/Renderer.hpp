
static unsigned int pixels[W*H];
static BITMAPINFO bmi;

static void putPixel(int x, int y, unsigned int color)
{
    if ((unsigned int)x < W && (unsigned int)y < H)
        pixels[y*W+x] = color;
}

static void clearScreen(unsigned int color)
{
    int i;
    for (i=0; i<W*H; ++i) pixels[i] = color;
}

static void circle(int cx, int cy, int r, unsigned int color)
{
    int y, x;
    for (y=-r; y<=r; ++y) // awful, will use real texture later
        for (x=-r; x<=r; ++x)
            if (x*x+y*y <= r*r) putPixel(cx+x, cy+y, color);
}

static void drawText(HDC dc, int x, int y, const char* s)
{
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(220,230,255));
    TextOutA(dc, x, y, s, (int)strlen(s));
}

static int screenX(u8 x) { return ((int)x * (W-1))/255; }
static int screenY(u8 y) { return ((int)y * (H-1))/255; }


static void render(HDC dc)
{
    int i;
    clearScreen(RGB(7,8,20));

    // Sparse starfield, real background later
    for (i=0; i<65; ++i) {
        int x = (i*137 + frameCounter*2) % W;
        int y = (i*83 + frameCounter) % H;
        putPixel(x,y,RGB(35,42,70));
    }

    for (i=0; i<MAX_ENEMIES; ++i) if (enemies[i].active)
        circle(screenX(enemies[i].x), screenY(enemies[i].y), 13, RGB(255,70,130));

    for (i=0; i<MAX_BULLETS; ++i) if (bullets[i].active) {
        unsigned int c = bullets[i].speed == 7 ? RGB(100,230,255) : RGB(255,190,70);
        circle(screenX(bullets[i].x), screenY(bullets[i].y), bullets[i].speed == 7 ? 4 : 5, c);
    }

    circle(screenX(playerX), screenY(playerY), 8, RGB(100,255,150));
    circle(screenX(playerX), screenY(playerY), 2, RGB(255,255,255));

    SetDIBitsToDevice(dc, 0,0,W,H,0,0,0,H,pixels,&bmi,DIB_RGB_COLORS);

    drawText(dc, 12, 10, "ARROWS Z SHIFT   ESC: QUIT");
    if (gameOver) drawText(dc, W/2-45, H/2, "DEFEATED!  ESC TO QUIT");
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (msg == WM_KEYDOWN && wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
    return DefWindowProc(hwnd,msg,wp,lp);
}

int main()
{
    HINSTANCE instance = GetModuleHandleA(NULL);
    int show = SW_SHOWDEFAULT;

    const char* cls = "CLoverEngine";
    WNDCLASSA wc;
    HWND hwnd;
    HDC dc;
    MSG msg;
    DWORD lastTick;

    initTables();
    memset(bullets, 0, sizeof(bullets));
    memset(enemies, 0, sizeof(enemies));
    memset(&wc, 0, sizeof(wc));

    wc.lpfnWndProc = wndProc;
    wc.hInstance = instance;
    wc.lpszClassName = cls;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    RECT windowRect;
    DWORD style = WS_OVERLAPPEDWINDOW;

    windowRect.left = 0;
    windowRect.top = 0;
    windowRect.right = W;
    windowRect.bottom = H;

    AdjustWindowRect(&windowRect, style, FALSE);

    hwnd = CreateWindowA(
        cls,
        "CLover Engine",
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        NULL,
        NULL,
        instance,
        NULL
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, show);
    dc = GetDC(hwnd);

    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = -H;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    lastTick = GetTickCount();

    for (;;) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                ReleaseDC(hwnd, dc);
                return (int)msg.wParam;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (GetTickCount() - lastTick >= 16) {
            lastTick = GetTickCount();

            if (!gameOver)
                updateGame();

            render(dc);
        }
        else {
            Sleep(1);
        }
    }
}