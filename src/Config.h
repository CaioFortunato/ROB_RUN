#pragma once
#include <windows.h>
#include <fstream>

struct Config {
    bool espPlayers = true, espVehicles = true;
    bool boxes = true, skeletons = false, names = true, distances = true, health = false;
    bool snaplines = false, crosshair = true, fovCircle = true;
    float maxDist = 300.f;
    COLORREF cCop = RGB(255, 112, 67), cRobber = RGB(76, 175, 80), cCivil = RGB(189, 189, 189);

    bool aimbot = false, silentAim = false, triggerBot = false, zeroSens = true;
    int aimKey = 0x05, triggerKey = 0x06;
    float aimFov = 90.f, aimSmooth = 4.f, aimHitchance = 65.f;
    int boneHead = 8;
    bool humanize = true;

    float gameFov = 100.f;
    int readHz = 60;

    void save(const char* p) {
        std::ofstream f(p);
        if (!f) return;
        f << maxDist << " " << aimFov << " " << aimSmooth << " " << aimHitchance << " "
            << gameFov << " " << readHz << " " << boneHead << "\n";
    }
    void load(const char* p) {
        std::ifstream f(p);
        if (!f) return;
        f >> maxDist >> aimFov >> aimSmooth >> aimHitchance >> gameFov >> readHz >> boneHead;
    }
};

inline Config cfg;