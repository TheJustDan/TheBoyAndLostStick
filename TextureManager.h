#pragma once
#include <Windows.h>
#include <map>
#include <string>
#include <vector>

struct Pixel {
    BYTE b, g, r, a;
};

class TextureManager {
    std::map<std::string, HBITMAP> textures;
public:
    void Load(std::string name, std::wstring path) {
        HBITMAP hBmp = (HBITMAP)LoadImageW(NULL, path.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
        if (hBmp) textures[name] = hBmp;
    }

    void LoadSnowTexture(std::string name, std::wstring path, COLORREF transparentColor) {
        HBITMAP hSrcBmp = (HBITMAP)LoadImageW(NULL, path.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
        if (!hSrcBmp) return;

        BITMAP bm;
        GetObject(hSrcBmp, sizeof(bm), &bm);

        HDC hdc = GetDC(NULL);
        BITMAPINFO srcBmi = {0};
        srcBmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        srcBmi.bmiHeader.biWidth = bm.bmWidth;
        srcBmi.bmiHeader.biHeight = bm.bmHeight;
        srcBmi.bmiHeader.biPlanes = 1;
        srcBmi.bmiHeader.biBitCount = 32;
        srcBmi.bmiHeader.biCompression = BI_RGB;

        std::vector<Pixel> srcPixels(bm.bmWidth * bm.bmHeight);
        GetDIBits(hdc, hSrcBmp, 0, bm.bmHeight, srcPixels.data(), &srcBmi, DIB_RGB_COLORS);

        BITMAPINFO dstBmi = srcBmi;
        dstBmi.bmiHeader.biHeight = -bm.bmHeight;

        void* pBits = nullptr;
        HBITMAP hDstBmp = CreateDIBSection(hdc, &dstBmi, DIB_RGB_COLORS, &pBits, NULL, 0);

        if (!hDstBmp) {
            ReleaseDC(NULL, hdc);
            DeleteObject(hSrcBmp);
            return;
        }

        Pixel* dstPixels = (Pixel*)pBits;
        BYTE transparentR = GetRValue(transparentColor);
        BYTE transparentG = GetGValue(transparentColor);
        BYTE transparentB = GetBValue(transparentColor);

        for (int i = 0; i < bm.bmWidth * bm.bmHeight; ++i) {
            if (srcPixels[i].r == transparentR && srcPixels[i].g == transparentG && srcPixels[i].b == transparentB) {

                dstPixels[i] = { 0, 0, 0, 0 };
            } else {

                dstPixels[i] = { 255, 255, 255, 255 };
            }
        }

        ReleaseDC(NULL, hdc);
        DeleteObject(hSrcBmp);

        textures[name] = hDstBmp;
    }

    HBITMAP Get(std::string name) {
        return textures.count(name) ? textures[name] : NULL;
    }
    ~TextureManager() {
        for (auto& pair : textures) DeleteObject(pair.second);
    }
};

inline TextureManager texMgr;