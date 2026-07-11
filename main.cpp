#include <Windows.h>
#include <string>
#include <algorithm>
#include <cmath>
#include "Entities.h"
#include "SoundManager.h"

int gameState = 0;

const int VIRT_W = 320;
const int VIRT_H = 240;
const int GAME_W = 800;
const int GAME_H = 600;

bool isFullscreen = false;
int mapWidth = 2000;
int mapHeight = 2000;

AbandonedHouse abHouse;

//фулскрин экран
void ToggleFullscreen(HWND hWnd) {
    static WINDOWPLACEMENT wpPrev = { sizeof(wpPrev) };
    DWORD dwStyle = GetWindowLong(hWnd, GWL_STYLE);
    if (dwStyle & WS_OVERLAPPEDWINDOW) {
        MONITORINFO mi = { sizeof(mi) };
        if (GetWindowPlacement(hWnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            isFullscreen = true;
            SetWindowLong(hWnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hWnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        isFullscreen = false;
        SetWindowLong(hWnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hWnd, &wpPrev);
        SetWindowPos(hWnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

//главный обработчик событий
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND: return 1; //убираем мерцание
    case WM_KEYDOWN:
        if (wp == VK_F4) ToggleFullscreen(hWnd);
        if ((gameState == 2 || gameState == 3) && wp == VK_RETURN) {
            PostQuitMessage(0);
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rc; GetClientRect(hWnd, &rc);

        //рисуем сначала на невидимом холсте
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBM = CreateCompatibleBitmap(hdc, VIRT_W, VIRT_H);
        HBITMAP oldBM = (HBITMAP)SelectObject(memDC, memBM);

        //выведение смерти/победы
        if (gameState == 2 || gameState == 3) {
            HBRUSH blackBr = (HBRUSH)GetStockObject(BLACK_BRUSH);
            RECT fullRect = { 0, 0, VIRT_W, VIRT_H };
            FillRect(memDC, &fullRect, blackBr);
            SetBkMode(memDC, TRANSPARENT);

            HFONT hFontMain = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
                                          DEFAULT_PITCH, L"Arial");
            HFONT oldF = (HFONT)SelectObject(memDC, hFontMain);
            std::wstring mainTxt = (gameState == 2) ? L"YOU ARE DEAD" : L"You found a stick!";
            COLORREF mainColor = (gameState == 2) ? RGB(220, 0, 0) : RGB(255, 215, 0);
            SetTextColor(memDC, mainColor);

            SIZE mainSize;
            GetTextExtentPoint32W(memDC, mainTxt.c_str(), (int)mainTxt.length(), &mainSize);
            int mainX = (VIRT_W - mainSize.cx) / 2;
            int mainY = (VIRT_H / 2) - mainSize.cy;
            TextOutW(memDC, mainX, mainY, mainTxt.c_str(), (int)mainTxt.length());

            HFONT hFontSub = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
                                         DEFAULT_PITCH, L"Arial");
            SelectObject(memDC, hFontSub);
            SetTextColor(memDC, RGB(180, 180, 180));

            //подсказка
            std::wstring subTxt = L"Press Enter to Exit";
            SIZE subSize;
            GetTextExtentPoint32W(memDC, subTxt.c_str(), (int)subTxt.length(), &subSize);
            int subX = (VIRT_W - subSize.cx) / 2;
            int subY = mainY + mainSize.cy + 10;
            TextOutW(memDC, subX, subY, subTxt.c_str(), (int)subTxt.length());

            SelectObject(memDC, oldF);
            DeleteObject(hFontMain);
            DeleteObject(hFontSub);
        } else {
            //камера и частицы снега
            mainCam.Follow(hero.x, hero.y, hero.width, hero.height, VIRT_W, VIRT_H, mapWidth, mapHeight);
            snowMng.Update((int)mainCam.x, (int)mainCam.y, VIRT_W, VIRT_H);

            //фон игры
            HBITMAP hBg = texMgr.Get("background");
            if (hBg) {
                HDC bgDC = CreateCompatibleDC(memDC);
                SelectObject(bgDC, hBg);
                BitBlt(memDC, 0, 0, VIRT_W, VIRT_H, bgDC, (int)mainCam.x, (int)mainCam.y, SRCCOPY);
                DeleteDC(bgDC);
            }

            int pX = (int)(hero.x - mainCam.x + hero.width / 2);
            int pY = (int)(hero.y - mainCam.y + hero.height / 2);

            //отрисовка объектов
            DrawZOrderedWorld(memDC);
            snowMng.Draw(memDC);
            vignette.Draw(memDC, pX, pY);

            //вывод текущей задачи
            HFONT hFont = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
                                      DEFAULT_PITCH, L"Arial");
            HFONT oldF = (HFONT)SelectObject(memDC, hFont);
            SetBkMode(memDC, TRANSPARENT);
            SetTextColor(memDC, RGB(255, 255, 255));

            std::wstring txt = (gameState == 0) ? L"Task: Find the Stick." : L"Task: Come back home.";
            TextOutW(memDC, 10, 10, txt.c_str(), (int)txt.length());

            //показ взаимодействия
            if (gameState == 0) {
                float d = (float)sqrt(pow(hero.x - stick.x, 2) + pow(hero.y - stick.y, 2));
                if (d < 25.0f) {
                    SetTextColor(memDC, RGB(255, 255, 0));
                    TextOutW(memDC, 10, 25, L"Press 'E' to pick up", 20);
                }
            } else if (gameState == 1) {
                float distToHouse = (float)sqrt(pow(hero.x - (playerHome.x + 60), 2) + pow(hero.y - (playerHome.y + 110), 2));
                if (distToHouse < 25.0f) {
                    SetTextColor(memDC, RGB(255, 255, 0));
                    TextOutW(memDC, 10, 25, L"Press 'E' to enter home", 23);
                }
            }
            SelectObject(memDC, oldF);
            DeleteObject(hFont);
        }

        //масштабирование карты под окно
        SetStretchBltMode(hdc, COLORONCOLOR);
        if (isFullscreen) {
            float scale = (std::min)((float)rc.right / VIRT_W, (float)rc.bottom / VIRT_H);
            int fw = (int)(VIRT_W * scale), fh = (int)(VIRT_H * scale);
            int ox = (rc.right - fw) / 2, oy = (rc.bottom - fh) / 2;
            HBRUSH blackBr = (HBRUSH)GetStockObject(BLACK_BRUSH);
            RECT leftRect = {0, 0, ox, rc.bottom}, rightRect = {ox + fw, 0, rc.right, rc.bottom};
            FillRect(hdc, &leftRect, blackBr);
            FillRect(hdc, &rightRect, blackBr);
            StretchBlt(hdc, ox, oy, fw, fh, memDC, 0, 0, VIRT_W, VIRT_H, SRCCOPY);
        } else {
            StretchBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, VIRT_W, VIRT_H, SRCCOPY);
        }

        //очистка памяти
        SelectObject(memDC, oldBM);
        DeleteObject(memBM);
        DeleteDC(memDC);
        EndPaint(hWnd, &ps);
    } return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hWnd, msg, wp, lp);
}

//название окна(игры)
int WINAPI WinMain(HINSTANCE hI, HINSTANCE hP, LPSTR a, int n) {
    srand(GetTickCount());
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hI;
    wc.lpszClassName = L"FinalBase";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hWnd = CreateWindowW(L"FinalBase", L"The Boy and the Lost Stick", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 816, 639, 0, 0, hI, 0);

    //координаты заброшенного дом
    abHouse.x = mapWidth - 400;
    abHouse.y = mapHeight - 400;

    //загрузка ресурсов
    texMgr.Load("hero", L"textures/hero_sheet.bmp");
    texMgr.Load("fake_hero", L"textures/fake_hero_sheet.bmp");
    texMgr.Load("background", L"textures/background.bmp");
    texMgr.Load("stick", L"textures/stick.bmp");
    texMgr.LoadSnowTexture("snow", L"textures/snow.bmp", RGB(255, 255, 255));
    texMgr.Load("tree", L"textures/tree.bmp");
    texMgr.Load("house", L"textures/house.bmp");
    texMgr.Load("house_abandoned", L"textures/house_abandoned.bmp"); // Загружаем текстуру нового дома!

    //фон
    HBITMAP hBg = texMgr.Get("background");
    if (hBg) {
        BITMAP bm; GetObject(hBg, sizeof(bm), &bm);
        mapWidth = bm.bmWidth; mapHeight = bm.bmHeight;
        abHouse.x = mapWidth - 400;
        abHouse.y = mapHeight - 400;
    }

    //сущность
    HBITMAP hStalker = texMgr.Get("fake_hero");
    if (hStalker) {
        BITMAP bm; GetObject(hStalker, sizeof(bm), &bm);
        stalker.fw = bm.bmWidth / 4;
        stalker.fh = bm.bmHeight / 4;
    }

    ShowWindow(hWnd, n);
    UpdateWindow(hWnd);

    bool stickPlaced = false;
    while (!stickPlaced) {
        stick.x = 900;
        stick.y = 800;
        float dxH = stick.x - 100, dyH = stick.y - 100;
        float distSq = dxH * dxH + dyH * dyH;
        if (distSq > 160000.0f && distSq < 1440000.0f) {
            stickPlaced = true;
        }
    }

    forest.clear();
    forest.push_back({150, 200});
    forest.push_back({280, 220});
    forest.push_back({100, 350});

    int attempts = 0;
    while (forest.size() < 60 && attempts < 1000) {
        attempts++;
        Tree nt;
        nt.x = rand() % (mapWidth - 100) + 50;
        nt.y = rand() % (mapHeight - 100) + 50;

        bool tooClose = false;

        float dxH = nt.x - 100, dyH = nt.y - 100;
        if ((dxH * dxH + dyH * dyH) < 40000.0f) tooClose = true;

        float dxAH = nt.x - abHouse.x, dyAH = nt.y - abHouse.y;
        if ((dxAH * dxAH + dyAH * dyAH) < 40000.0f) tooClose = true;

        float dxS = nt.x - 900.0f;
        float dyS = nt.y - 800.0f;
        if ((dxS * dxS + dyS * dyS) < 3600.0f) tooClose = true;

        if (!tooClose) {
            for (auto& t : forest) {
                float dxT = nt.x - t.x, dyT = nt.y - t.y;
                if ((dxT * dxT + dyT * dyT) < 10000.0f) { tooClose = true; break; }
            }
        }

        if (!tooClose) forest.push_back(nt);
    }

    soundMng.PlayBackground(L"sounds/background.mp3");

    MSG msg = {0};
    int animT = 0;
    bool isAlertPlaying = false;

    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            if (gameState == 0 || gameState == 1) {
                int spd = 1;
                int nextX = hero.x, nextY = hero.y;
                bool moved = false;

                if (GetAsyncKeyState(VK_UP))    { nextY -= spd; hero.dir = 3; moved = true; }
                if (GetAsyncKeyState(VK_DOWN))  { nextY += spd; hero.dir = 0; moved = true; }
                if (GetAsyncKeyState(VK_LEFT))  { nextX -= spd; hero.dir = 2; moved = true; }
                if (GetAsyncKeyState(VK_RIGHT)) { nextX += spd; hero.dir = 1; moved = true; }

                if (stalker.spawned) {
                    stalker.Update(hero.x, hero.y);

                    if (!isAlertPlaying) {
                        soundMng.PlayDisturbing(L"sounds/disturbing.mp3");
                        isAlertPlaying = true;
                    }

                    static int sAnim = 0;
                    if (++sAnim > 25) { stalker.frame = (stalker.frame + 1) % 4; sAnim = 0; }

                    float dx = hero.x - stalker.x;
                    float dy = hero.y - stalker.y;
                    if ((dx * dx + dy * dy) < 400.0f) {
                        gameState = 2;
                        mciSendStringW(L"stop alert", NULL, 0, NULL);
                        mciSendStringW(L"close alert", NULL, 0, NULL);
                    }
                }

                //взаимодействие на Е
                if (GetAsyncKeyState(0x45) & 0x8001) {
                    if (gameState == 0) {
                        float dx = hero.x - stick.x, dy = hero.y - stick.y;
                        if ((dx*dx + dy*dy) < 900.0f) {
                            stick.picked = true; hero.hasStick = true;
                            gameState = 1;
                            soundMng.PlayEffect(L"sounds/effect.mp3");
                            stalker.spawned = true;
                            stalker.x = hero.x + 400; stalker.y = hero.y + 400;
                        }
                    } else if (gameState == 1) {
                        float dx = hero.x - (playerHome.x + 60), dy = hero.y - (playerHome.y + 110);
                        if ((dx*dx + dy*dy) < 900.0f) {
                            gameState = 3;
                            mciSendStringW(L"stop alert", NULL, 0, NULL);
                            mciSendStringW(L"close alert", NULL, 0, NULL);
                        }
                    }
                }

                if (!IsMapSolid(nextX + hero.width / 2, nextY + hero.height)) {
                    hero.x = nextX;
                    hero.y = nextY;
                }
                hero.x = (std::max)(0, (std::min)(hero.x, mapWidth - hero.width));
                hero.y = (std::max)(0, (std::min)(hero.y, mapHeight - hero.height));

                if (moved) {
                    if (++animT > 20) { hero.frame = (hero.frame + 1) % 4; animT = 0; }
                } else hero.frame = 0;
            }

            InvalidateRect(hWnd, NULL, FALSE);
            Sleep(10);
        }
    }
    return (int)msg.wParam;
}