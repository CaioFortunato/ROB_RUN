#include <windows.h>
#include <cstdio>
#include <random>
#include <atomic>
#include <vector>
#include <algorithm>
#include "Draw.h"
#include "ESP.h"

static std::atomic<bool> running{ true };
static float accX = 0.f, accY = 0.f;
static bool sensStolen = false;
static float sensBackup[2] = { 1.f, 1.f };

static void keyOnce(int vk, bool& st) {
    bool d = (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (d && !st) st = true; else if (!d) st = false;
}

int main() {
    SetConsoleTitleA("rroverlay");
    cfg.load("rr.cfg");
    if (!proc::isAdmin()) printf("[!] sem privilegio de admin\n");
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);

    if (!draw::create()) { printf("[x] overlay falhou\n"); return 1; }
    proc::writeEnabled = true;

    bool insDown = false, endDown = false;
    int localId = 0;
    std::vector<sdk::Entity> ents;
    Cam cam{};

    while (running) {
        keyOnce(VK_INSERT, insDown);
        if (insDown) draw::setInteractive(!draw::interactive);
        keyOnce(VK_END, endDown);
        if (endDown) running = false;

        if (!proc::alive()) {
            proc::detach();
            while (running && !proc::attach()) {
                Sleep(1000);
                keyOnce(VK_END, endDown); if (endDown) running = false;
            }
            if (proc::h) sdk::init();
        }
        if (!proc::h) { Sleep(200); continue; }

        if (!sdk::battle) {
            static int t = 0;
            if (++t % 120 == 0) sdk::init();
            Sleep(16);
            continue;
        }

        HWND gw = proc::gameWindow();
        if (!gw || !draw::begin(gw)) { Sleep(100); continue; }
        cam.w = draw::W; cam.h = draw::H;

        if (sdk::cam && sdk::readCam(cam)) {
            sdk::snapshot(ents, cam, cfg.boneHead);

            float best = 4.f;
            for (auto& e : ents) if (e.dist < best) { best = e.dist; localId = e.id; }

            int target = 0;
            Vec2 bestPt{};
            float bestAng = cfg.aimFov;
            int cx = cam.w / 2, cy = cam.h / 2;
            for (auto& e : ents) {
                if (e.id == localId || e.dist > cfg.maxDist) continue;
                Vec2 s;
                if (!cam.w2s(e.head, s)) continue;
                float ang = dist2d(s, { (float)cx, (float)cy }) / (cam.h * 0.5f) * (cam.fov * 0.5f);
                if (ang < bestAng) { bestAng = ang; target = e.id; bestPt = s; }
            }

            sdk::setAim(cfg.silentAim ? target : 0);
            if (cfg.gameFov > 1.f) sdk::setFov(cfg.gameFov);

            if (cfg.zeroSens && sdk::sens) {
                if (!sensStolen) {
                    sensBackup[0] = sdk::getSens(false);
                    sensBackup[1] = sdk::getSens(true);
                    sdk::setSens(false, 0.f);
                    sdk::setSens(true, 0.f);
                    sensStolen = true;
                }
            }
            else if (sensStolen) {
                sdk::setSens(false, sensBackup[0]);
                sdk::setSens(true, sensBackup[1]);
                sensStolen = false;
            }

            if (cfg.aimbot && target && (GetAsyncKeyState(cfg.aimKey) & 0x8000)) {
                static std::mt19937 rng{ std::random_device{}() };
                bool pass = (rng() % 100) < (unsigned)cfg.aimHitchance;
                if (pass) {
                    std::uniform_real_distribution<float> j(-0.6f, 0.6f);
                    float dx = bestPt.x - cx, dy = bestPt.y - cy;
                    if (cfg.humanize) { dx += j(rng); dy += j(rng); }
                    accX += dx / cfg.aimSmooth;
                    accY += dy / cfg.aimSmooth;
                    int mx = (int)accX, my = (int)accY;
                    if (mx || my) {
                        accX -= mx; accY -= my;
                        INPUT in{};
                        in.type = INPUT_MOUSE;
                        in.mi.dx = mx; in.mi.dy = my;
                        in.mi.dwFlags = MOUSEEVENTF_MOVE;
                        SendInput(1, &in, sizeof(INPUT));
                    }
                }
            }

            if (cfg.triggerBot && target && (GetAsyncKeyState(cfg.triggerKey) & 0x8000)
                && dist2d(bestPt, { (float)cx, (float)cy }) < 12.f) {
                INPUT in{};
                in.type = INPUT_MOUSE;
                in.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
                SendInput(1, &in, sizeof(INPUT));
                Sleep(8);
                in.mi.dwFlags = MOUSEEVENTF_LEFTUP;
                SendInput(1, &in, sizeof(INPUT));
            }

            drawESP(cam, ents, localId);
        }

        if (draw::interactive) drawMenu(running);
        draw::end();

        Sleep(1000 / std::clamp(cfg.readHz, 15, 144));
    }

    if (sensStolen) { sdk::setSens(false, sensBackup[0]); sdk::setSens(true, sensBackup[1]); }
    proc::detach();
    draw::destroy();
    return 0;
}