#pragma once
#include <Windows.h>
#include "TextureManager.h"
#include "Camera.h"
#include <algorithm>
#include <vector>
#include <cmath>

struct AbandonedHouse;
extern AbandonedHouse abHouse;

//игрок
struct Player {
    int x = 100, y = 100;
    int width = 0, height = 0;
    int dir = 0, frame = 0;
    bool hasStick = false;

    void Draw(HDC hdc) {
        HBITMAP hTex = texMgr.Get("hero");
        if (!hTex) return;
        BITMAP bm; GetObject(hTex, sizeof(bm), &bm);
        int fw = bm.bmWidth / 4;
        int fh = bm.bmHeight / 4;
        width = fw; height = fh;

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, hTex);
        TransparentBlt(hdc, x - (int)mainCam.x, y - (int)mainCam.y, fw, fh,
                       memDC, frame * fw, dir * fh, fw, fh, RGB(255, 255, 255));
        SelectObject(memDC, oldBmp);
        DeleteDC(memDC);

    }
};

//палка
struct Stick {
    int x, y;
    int size = 0;
    bool picked = false;
    void Draw(HDC hdc) {
        if (picked) return;
        HBITMAP hTex = texMgr.Get("stick");
        if (!hTex) return;
        BITMAP bm; GetObject(hTex, sizeof(bm), &bm);
        size = bm.bmWidth;

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, hTex);
        TransparentBlt(hdc, x - (int)mainCam.x, y - (int)mainCam.y, size, bm.bmHeight,
                       memDC, 0, 0, size, bm.bmHeight, RGB(255, 255, 255));
        SelectObject(memDC, oldBmp);
        DeleteDC(memDC);
    }
};

//дерево
struct Tree {
    int x, y;
    int w = 0, h = 0;

    void Draw(HDC hdc) {
        HBITMAP hTex = texMgr.Get("tree");
        if (!hTex) return;
        if (w == 0) {
            BITMAP bm;
            GetObject(hTex, sizeof(bm), &bm);
            w = bm.bmWidth;
            h = bm.bmHeight;
        }
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(memDC, hTex);
        TransparentBlt(hdc, (int)(x - mainCam.x), (int)(y - mainCam.y), w, h,
                       memDC, 0, 0, w, h, RGB(255, 255, 255));

        SelectObject(memDC, old);
        DeleteDC(memDC);
    }

    bool IsSolid(float px, float py) {
        if (w == 0) return false;

        int trunkW = 20;
        int trunkH = 20;

        int tx = x + (w / 2) - (trunkW / 2);
        int ty = y + h - trunkH;

        return (px >= tx && px <= tx + trunkW && py >= ty && py <= ty + trunkH);
    }
};

//снег
struct Snowflake {
    float x, y;
    float vSpeed, hSpeed;
    float scale;
    float alpha;
    void Update() { x += hSpeed; y += vSpeed; }
};

//спавн снега
class SnowManager {
    std::vector<Snowflake> flakes;
    const int MAX_SNOW = 200;
public:
    void Update(int camX, int camY, int camW, int camH) {
        for (auto it = flakes.begin(); it != flakes.end(); ) {
            if (it->y > camY + camH + 50 || it->x < camX - 150 || it->x > camX + camW + 150)
                it = flakes.erase(it);
            else { it->Update(); ++it; }
        }
        if (flakes.size() < MAX_SNOW && (rand() % 6 == 1)) {
            Snowflake n;
            n.x = (float)(camX - 100 + (rand() % (camW + 200)));
            n.y = (float)(camY - 20);
            n.vSpeed = (float)(2 + (rand() % 200) / 100.0f);
            n.hSpeed = -1.5f;
            n.scale = (float)(0.5f + (rand() % 100) / 100.0f);
            n.alpha = (float)(0.3f + (rand() % 50) / 100.0f);
            flakes.push_back(n);
        }
    }
    void Draw(HDC hdc) {
        HBITMAP hSnow = texMgr.Get("snow");
        if (!hSnow) return;
        BITMAP bm; GetObject(hSnow, sizeof(bm), &bm);
        HDC srcDC = CreateCompatibleDC(hdc);
        SelectObject(srcDC, hSnow);
        for (auto& f : flakes) {
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(f.alpha * 255), AC_SRC_ALPHA };
            AlphaBlend(hdc, (int)(f.x - mainCam.x), (int)(f.y - mainCam.y), (int)(bm.bmWidth * f.scale), (int)(bm.bmHeight * f.scale),
                       srcDC, 0, 0, bm.bmWidth, bm.bmHeight, bf);
        }
        DeleteDC(srcDC);
    }
};

//дом
struct House {
    int x = 43;
    int y = 3;
    int w = 0, h = 0;

    void Draw(HDC hdc) {
        HBITMAP hBmp = texMgr.Get("house");
        if (!hBmp) return;

        if (w == 0 || h == 0) {
            BITMAP bm;
            GetObject(hBmp, sizeof(bm), &bm);
            w = bm.bmWidth;
            h = bm.bmHeight;
        }

        if (x - mainCam.x + w < -200 || x - mainCam.x > 320 + 200 ||
            y - mainCam.y + h < -200 || y - mainCam.y > 240 + 200) return;

        HDC srcDC = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(srcDC, hBmp);

        TransparentBlt(hdc, (int)(x - mainCam.x), (int)(y - mainCam.y), w, h,
                       srcDC, 0, 0, w, h, RGB(255, 255, 255));

        SelectObject(srcDC, old);
        DeleteDC(srcDC);
    }

    bool IsSolid(int px, int py) {
        if (w == 0 || h == 0) return false;
        int solidTop = y + 40;
        int solidBottom = y + h + 9;
        int expansion = -4;
        int solidLeft = x + expansion;
        int solidRight = x + w - expansion;
        return (px > solidLeft && px < solidRight && py > solidTop && py < solidBottom);
    }
};

struct AbandonedHouse {
    int x, y, w = 0, h = 0;

    void Draw(HDC hdc) {
        HBITMAP hBmp = texMgr.Get("house_abandoned");

        if (w == 0 || h == 0) {
            BITMAP bm;
            GetObject(hBmp, sizeof(bm), &bm);
            w = bm.bmWidth;
            h = bm.bmHeight;
        }

        if (x - mainCam.x + w < -100 || x - mainCam.x > 320 + 100 ||
            y - mainCam.y + h < -100 || y - mainCam.y > 240 + 100) return;

        HDC srcDC = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(srcDC, hBmp);

        TransparentBlt(hdc, (int)(x - mainCam.x), (int)(y - mainCam.y), w, h,
                       srcDC, 0, 0, w, h, RGB(255, 255, 255));

        SelectObject(srcDC, old);
        DeleteDC(srcDC);
    }

    bool IsSolid(int px, int py) {
        if (w == 0 || h == 0) return false;
        int solidTop = y + 40;
        int solidBottom = y + h + 9;
        int expansion = -4;
        int solidLeft = x + expansion;
        int solidRight = x + w - expansion;
        return (px > solidLeft && px < solidRight && py > solidTop && py < solidBottom);
    }
};

//виньетка
struct VignetteManager {
    HBITMAP hVignette = NULL;
    unsigned char* pBits = NULL;
    int w = 320, h = 240;

    void Init(HDC hdc) {
        if (hVignette) return;
        BITMAPINFO bmi = { 0 };
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h;

        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        hVignette = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&pBits, NULL, 0);
    }

    void Update(int playerScreenX, int playerScreenY) {
        if (!pBits) return;

        float maxDist = sqrt((w/2.0f) * (w/2.0f) + (h/2.0f) * (h/2.0f)) * 0.3f;

        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                float dx = x - (float)playerScreenX;
                float dy = y - (float)playerScreenY;
                float dist = sqrt(dx * dx + dy * dy);

                float factor = dist / maxDist;
                if (factor > 1.0f) factor = 1.0f;
                factor = pow(factor, 2.5f);

                int idx = (y * w + x) * 4;
                pBits[idx] = 0;     // B
                pBits[idx + 1] = 0; // G
                pBits[idx + 2] = 0; // R
                pBits[idx + 3] = (unsigned char)(factor * 230);
            }
        }
    }

    void Draw(HDC hdc, int targetX, int targetY) {
        Init(hdc);
        Update(targetX, targetY);

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(memDC, hVignette);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };

        AlphaBlend(hdc, 0, 0, w, h, memDC, 0, 0, w, h, bf);

        SelectObject(memDC, old);
        DeleteDC(memDC);
    }
};

//враг(существо)
struct Enemy {
    float x = 0, y = 0;
    int dir = 0, frame = 0;
    float speed = 1.5f;
    bool spawned = false;

    int fw = 0;
    int fh = 0;

    void Update(int targetX, int targetY) {
        if (!spawned) return;
        if (fh == 0) {
            HBITMAP hTex = texMgr.Get("fake_hero");
            if (hTex) {
                BITMAP bm; GetObject(hTex, sizeof(bm), &bm);
                fw = bm.bmWidth / 4;
                fh = bm.bmHeight / 4;
            }
        }

        float dx = (float)(targetX - x);
        float dy = (float)(targetY - y);
        float dist = sqrt(dx * dx + dy * dy);
        if (dist > 2.0f) {
            x += (dx / dist) * speed;
            y += (dy / dist) * speed;
            if (abs(dx) > abs(dy)) dir = (dx > 0) ? 1 : 2;
            else dir = (dy > 0) ? 0 : 3;
        }
    }

    void Draw(HDC hdc) {
        if (!spawned) return;
        HBITMAP hTex = texMgr.Get("fake_hero");
        if (!hTex) return;

        HDC srcDC = CreateCompatibleDC(hdc);
        HBITMAP oldBmp = (HBITMAP)SelectObject(srcDC, hTex);

        TransparentBlt(hdc,
            (int)x - (int)mainCam.x, (int)y - (int)mainCam.y, fw, fh,
            srcDC,
            frame * fw, dir * fh, fw, fh,
            RGB(255, 255, 255));

        SelectObject(srcDC, oldBmp);
        DeleteDC(srcDC);
    }
};

inline Enemy stalker;
inline VignetteManager vignette;
inline std::vector<Tree> forest;
inline SnowManager snowMng;
inline Player hero;
inline Stick stick;
inline House playerHome;

struct RenderItem {
    int depth;
    int type;
    void* objPtr;
};

//отрисовка объектов
inline void DrawZOrderedWorld(HDC hdc) {
    std::vector<RenderItem> scene;

    scene.push_back(RenderItem{ (int)(playerHome.y + playerHome.h), 3, &playerHome });
    scene.push_back(RenderItem{ (int)(abHouse.y + abHouse.h), 5, &abHouse });

    for (auto& t : forest) {
        scene.push_back({ t.y + t.h, 0, &t });
    }

    if (!stick.picked) scene.push_back({ stick.y + 10, 2, &stick });

    scene.push_back({ (int)hero.y + hero.height, 1, &hero });

    if (stalker.spawned) scene.push_back({ (int)stalker.y + stalker.fh - 2, 4, &stalker });
    std::sort(scene.begin(), scene.end(), [](const RenderItem& a, const RenderItem& b) {
        return a.depth < b.depth;
    });

    for (auto& item : scene) {
        if (item.type == 0)      ((Tree*)item.objPtr)->Draw(hdc);
        else if (item.type == 1) ((Player*)item.objPtr)->Draw(hdc);
        else if (item.type == 2) ((Stick*)item.objPtr)->Draw(hdc);
        else if (item.type == 3) ((House*)item.objPtr)->Draw(hdc);
        else if (item.type == 4) ((Enemy*)item.objPtr)->Draw(hdc);
        else if (item.type == 5) ((AbandonedHouse*)item.objPtr)->Draw(hdc);
    }
}

//коллизия
bool IsMapSolid(float nx, float ny) {
    if (playerHome.IsSolid(nx, ny)) return true;
    if (abHouse.IsSolid(nx, ny)) return true;

    for (auto& t : forest) {
        if (t.IsSolid(nx, ny)) return true;
    }
    return false;
}
