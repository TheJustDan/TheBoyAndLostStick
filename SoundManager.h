#pragma once
#include <Windows.h>
#include <string>

#pragma comment(lib, "winmm.lib")

struct SoundManager {
    void PlayBackground(std::wstring filePath) {
        mciSendStringW(L"close bgMusic", NULL, 0, NULL);
        mciSendStringW((L"open \"" + filePath + L"\" type mpegvideo alias bgMusic").c_str(), NULL, 0, NULL);
        mciSendStringW(L"play bgMusic repeat", NULL, 0, NULL);
    }

    void PlayEffect(std::wstring filePath) {
        mciSendStringW(L"close itemPick", NULL, 0, NULL);
        mciSendStringW((L"open \"" + filePath + L"\" type mpegvideo alias itemPick").c_str(), NULL, 0, NULL);
        mciSendStringW(L"play itemPick", NULL, 0, NULL);
    }

    void PlayDisturbing(const std::wstring& path) {
    mciSendStringW(L"close alert", NULL, 0, NULL);
    std::wstring cmd = L"open \"" + path + L"\" type mpegvideo alias alert";
    mciSendStringW(cmd.c_str(), NULL, 0, NULL);
    mciSendStringW(L"play alert repeat", NULL, 0, NULL);
}

    void SetVolume(int volume) {
        mciSendStringW((L"setaudio bgMusic volume to " + std::to_wstring(volume)).c_str(), NULL, 0, NULL);
        mciSendStringW((L"setaudio alert volume to " + std::to_wstring(volume)).c_str(), NULL, 0, NULL);
    }

    void Stop() {
        mciSendStringW(L"stop bgMusic", NULL, 0, NULL);
        mciSendStringW(L"close bgMusic", NULL, 0, NULL);
        mciSendStringW(L"stop alert", NULL, 0, NULL);
        mciSendStringW(L"close alert", NULL, 0, NULL);
        mciSendStringW(L"close itemPick", NULL, 0, NULL);
    }
};

inline SoundManager soundMng;