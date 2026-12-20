#include "ESP.h"
#include "Draw.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

static COLORREF roleColor(int role) {
    if (role == 0) return cfg.cCop;
    if (role == 1) return cfg.cRobber;
    return cfg.cCivil;
}

static int tab = 0;

void drawESP(const Cam& c, const std::vector<sdk::Entity>& ents, int localId) {
    int cx = c.w / 2, cy = c.h / 2;

    if (cfg.crosshair) {
        draw::line(cx - 8, cy, cx + 8, cy, RGB(255, 255, 255));
        draw::line(cx, cy - 8, cx, cy + 8, RGB(255, 255, 255));
    }
    if (cfg.fovCircle && (cfg.aimbot || cfg.silentAim)) {
        int r = (int)(std::tan(cfg.aimFov * 0.5f * 3.14159265f / 180.f) /
            std::tan(c.fov * 0.5f * 3.14159265f / 180.f) * (c.h * 0.5f));
        draw::circle(cx, cy, r, RGB(90, 90, 90));
    }

    int shown = 0;
    for (const auto& e : ents) {
        if (e.id == localId || e.dist > cfg.maxDist) continue;
        Vec2 hp, fp;
        if (!c.w2s(e.head, hp) || !c.w2s(e.pos, fp)) continue;
        float h = fp.y - hp.y;
        if (h < 3.f) continue;
        float w = h * 0.42f;
        COLORREF col = roleColor(e.role);
        ++shown;

        if (cfg.boxes) draw::rect((int)(hp.x - w / 2), (int)hp.y, (int)(hp.x + w / 2), (int)fp.y, col);
        if (cfg.skeletons) draw::line((int)hp.x, (int)hp.y, (int)fp.x, (int)fp.y, col);
        if (cfg.snaplines) draw::line(cx, c.h, (int)fp.x, (int)fp.y, col);
        if (cfg.health && e.maxHp > 0.f) {
            float f = std::clamp(e.hp / e.maxHp, 0.f, 1.f);
            draw::fill((int)(hp.x - w / 2) - 5, (int)hp.y, (int)(hp.x - w / 2) - 2, (int)fp.y, RGB(20, 20, 20));
            draw::fill((int)(hp.x - w / 2) - 5, (int)(fp.y - (fp.y - hp.y) * f), (int)(hp.x - w / 2) - 2, (int)fp.y, RGB(90, 220, 90));
        }
        if (cfg.names && !e.name.empty()) draw::text((int)(hp.x - w / 2), (int)hp.y - 14, col, e.name.c_str());
        if (cfg.distances) {
            char b[32];
            snprintf(b, sizeof(b), "%dm%s", (int)e.dist, e.inVehicle ? " [car]" : "");
            draw::text((int)(hp.x - w / 2), (int)fp.y + 2, col, b);
        }
    }

    char hud[160];
    snprintf(hud, sizeof(hud), "ROB RUN | alvos: %d | fov: %.0f | offset: %s", shown, c.fov, sdk::lastError.c_str());
    draw::text(10, 10, RGB(120, 255, 160), hud);
    draw::text(10, 26, RGB(140, 140, 140), "INSERT menu | END sair");
}

void drawMenu(bool& running) {
    const int x = 20, y = 60, w = 440, h = 420;
    draw::fill(x, y, x + w, y + h, RGB(18, 18, 18));
    draw::rect(x, y, x + w, y + h, RGB(0, 180, 110));
    draw::textBig(x + 12, y + 8, RGB(0, 220, 130), "ROB RUN // externo");

    const char* names[3] = { "Visual", "Aim", "Misc" };
    for (int i = 0; i < 3; ++i)
        if (draw::button(x + 12 + i * 84, y + 36, 78, 22, names[i], tab == i)) tab = i;
    draw::line(x + 8, y + 66, x + w - 8, y + 66, RGB(60, 60, 60));

    int cy = y + 82;
    if (tab == 0) {
        draw::checkbox(x + 14, cy, "ESP jogador", cfg.espPlayers); cy += 20;
        draw::checkbox(x + 14, cy, "Caixas", cfg.boxes); cy += 20;
        draw::checkbox(x + 14, cy, "Skeleton", cfg.skeletons); cy += 20;
        draw::checkbox(x + 14, cy, "Nomes", cfg.names); cy += 20;
        draw::checkbox(x + 14, cy, "Distancia", cfg.distances); cy += 20;
        draw::checkbox(x + 14, cy, "Vida", cfg.health); cy += 20;
        draw::checkbox(x + 14, cy, "Snaplines", cfg.snaplines); cy += 20;
        draw::checkbox(x + 14, cy, "Crosshair", cfg.crosshair); cy += 30;
        draw::slider(x + 14, cy + 14, 220, "Alcance (m)", cfg.maxDist, 25.f, 800.f, 1);
    }
    else if (tab == 1) {
        draw::checkbox(x + 14, cy, "Aimbot", cfg.aimbot); cy += 20;
        draw::checkbox(x + 14, cy, "Silent aim", cfg.silentAim); cy += 20;
        draw::checkbox(x + 14, cy, "Trigger bot", cfg.triggerBot); cy += 20;
        draw::checkbox(x + 14, cy, "Zero sensibilidade", cfg.zeroSens); cy += 20;
        draw::checkbox(x + 14, cy, "Humanizar", cfg.humanize); cy += 30;
        draw::slider(x + 14, cy + 14, 220, "FOV do aim", cfg.aimFov, 10.f, 300.f, 2); cy += 46;
        draw::slider(x + 14, cy + 14, 220, "Smooth", cfg.aimSmooth, 1.f, 20.f, 3); cy += 46;
        draw::slider(x + 14, cy + 14, 220, "Hitchance", cfg.aimHitchance, 1.f, 100.f, 4);
    }
    else {
        draw::checkbox(x + 14, cy, "FOV circle", cfg.fovCircle); cy += 30;
        draw::slider(x + 14, cy + 14, 220, "FOV do jogo", cfg.gameFov, 70.f, 120.f, 5); cy += 46;
        draw::sliderInt(x + 14, cy + 14, 220, "Leitura (Hz)", cfg.readHz, 15, 144, 6); cy += 46;
        draw::sliderInt(x + 14, cy + 14, 220, "Bone cabeca", cfg.boneHead, 0, 40, 7);
    }

    if (draw::button(x + 12, y + h - 34, 80, 24, "Salvar")) cfg.save("rr.cfg");
    if (draw::button(x + 98, y + h - 34, 80, 24, "Carregar")) cfg.load("rr.cfg");
    if (draw::button(x + 184, y + h - 34, 80, 24, "Sair")) running = false;
}