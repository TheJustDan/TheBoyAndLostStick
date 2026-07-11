#pragma once

struct Camera {
    float x = 0, y = 0;
    void Follow(int targetX, int targetY, int targetW, int targetH, int viewW, int viewH, int mapW, int mapH) {
        float goalX = (float)(targetX + targetW / 2 - viewW / 2);
        float goalY = (float)(targetY + targetH / 2 - viewH / 2);

        if (mapW <= viewW) {
            x = (float)(mapW / 2 - viewW / 2);
        } else {
            x = goalX;
            if (x < 0) x = 0;
            if (x > mapW - viewW) x = (float)(mapW - viewW);
        }

        if (mapH <= viewH) {
            y = (float)(mapH / 2 - viewH / 2);
        } else {
            y = goalY;
            if (y < 0) y = 0;
            if (y > mapH - viewH) y = (float)(mapH - viewH);
        }
    }
};

inline Camera mainCam;