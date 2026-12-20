#pragma once
#include "Math.h"
#include "Process.h"
#include <string>
#include <vector>
#include <utility>
#include <cstdlib>

namespace sdk {

    struct O {
        uintptr_t gom = 0x2230768;
        uintptr_t e_game = 0x28;
        uintptr_t game_startProc = 0x98;
        uintptr_t game_gameModel = 0xD8;
        uintptr_t gm_battle = 0x10;
        uintptr_t b_entities = 0x90;
        uintptr_t b_camera = 0x358;
        uintptr_t b_aimTarget = 0x198;
        uintptr_t b_slots = 0x4D0;
        uintptr_t be_models = 0x50;
        uintptr_t be_global = 0xB0;
        uintptr_t global_sens = 0x58;
        uintptr_t sens_val = 0x10;
        uintptr_t sens_aim = 0x14;
        uintptr_t ch_skeleton = 0x138;
        uintptr_t ch_inVehicle = 0x1C8;
        uintptr_t ch_state = 0x1E0;
        uintptr_t st_hidden = 0x20;
        uintptr_t cam_pos = 0x10;
        uintptr_t cam_fwd = 0x3C;
        uintptr_t cam_right = 0x48;
        uintptr_t cam_up = 0x54;
        uintptr_t cam_state = 0xC0;
        uintptr_t cs_fov = 0xB0;
        uintptr_t aim_id = 0x10;
        uintptr_t aim_type = 0x14;
        uintptr_t slot_array = 0x10;
        uintptr_t slot_entityId = 0x20;
        uintptr_t slot_role = 0x28;
        uintptr_t slot_nick = 0x30;
        uintptr_t ch_health = 0x00;
        uintptr_t ch_maxHealth = 0x00;
    };

    inline O o;
    inline uintptr_t game = 0, gameModel = 0, battle = 0, cam = 0, aimTarget = 0, sens = 0;
    inline std::string lastError = "nao resolvido";

    struct Entity {
        int id = 0;
        Vec3 pos{}, head{};
        float dist = 0.f, hp = 0.f, maxHp = 0.f;
        int role = -1;
        std::string name;
        bool inVehicle = false;
    };

    inline bool readCam(Cam& c) {
        if (!cam) return false;
        c.pos = { proc::rd<float>(cam + o.cam_pos), proc::rd<float>(cam + o.cam_pos + 4), proc::rd<float>(cam + o.cam_pos + 8) };
        c.fwd = { proc::rd<float>(cam + o.cam_fwd), proc::rd<float>(cam + o.cam_fwd + 4), proc::rd<float>(cam + o.cam_fwd + 8) };
        c.right = { proc::rd<float>(cam + o.cam_right), proc::rd<float>(cam + o.cam_right + 4), proc::rd<float>(cam + o.cam_right + 8) };
        c.up = { proc::rd<float>(cam + o.cam_up), proc::rd<float>(cam + o.cam_up + 4), proc::rd<float>(cam + o.cam_up + 8) };
        uintptr_t st = proc::rd<uintptr_t>(cam + o.cam_state);
        float fov = st ? proc::rd<float>(st + o.cs_fov) : 0.f;
        c.fov = (fov > 25.f && fov < 130.f) ? fov : 90.f;
        return c.pos.finite() && c.fwd.len() > 0.9f;
    }

    inline bool probeGame(uintptr_t g) {
        if (!g) return false;
        if (!proc::rd<uintptr_t>(g + o.game_startProc)) return false;
        uintptr_t offs[2] = { o.game_gameModel, 0xD0 };
        for (uintptr_t off : offs) {
            uintptr_t gm = proc::rd<uintptr_t>(g + off);
            if (!gm) continue;
            uintptr_t bt = proc::rd<uintptr_t>(gm + o.gm_battle);
            if (!bt) continue;
            uintptr_t cm = proc::rd<uintptr_t>(bt + o.b_camera);
            if (!cm) continue;
            Vec3 p{ proc::rd<float>(cm + o.cam_pos), proc::rd<float>(cm + o.cam_pos + 4), proc::rd<float>(cm + o.cam_pos + 8) };
            if (!p.finite() || p.len() > 100000.f) continue;
            if (!proc::rd<uintptr_t>(bt + o.b_entities)) continue;
            game = g; gameModel = gm; battle = bt; cam = cm;
            aimTarget = proc::rd<uintptr_t>(bt + o.b_aimTarget);
            uintptr_t be = proc::rd<uintptr_t>(bt + o.b_entities);
            uintptr_t gl = proc::rd<uintptr_t>(be + o.be_global);
            sens = gl ? proc::rd<uintptr_t>(gl + o.global_sens) : 0;
            return true;
        }
        return false;
    }

    inline bool init() {
        game = gameModel = battle = cam = aimTarget = sens = 0;
        uintptr_t gom = proc::rd<uintptr_t>(proc::modUnity + o.gom);
        if (!gom) { lastError = "GameObjectManager nulo"; return false; }
        uintptr_t obj = proc::rd<uintptr_t>(gom + 0x8);
        for (int guard = 0; obj && guard < 20000; ++guard) {
            uintptr_t arr = proc::rd<uintptr_t>(obj + 0x30);
            int count = arr ? proc::rd<int>(arr + 0x18) : 0;
            if (count > 0 && count < 512) {
                for (int i = 0; i < count; ++i) {
                    uintptr_t comp = proc::rd<uintptr_t>(arr + 0x20 + i * 0x8);
                    if (!comp) continue;
                    if (probeGame(proc::rd<uintptr_t>(comp + o.e_game))) { lastError = "ok"; return true; }
                }
            }
            obj = proc::rd<uintptr_t>(obj + 0x8);
        }
        lastError = "cadeia nao encontrada";
        return false;
    }

    inline void readSlots(std::vector<std::pair<int, std::string>>& out) {
        out.clear();
        uintptr_t sm = battle ? proc::rd<uintptr_t>(battle + o.b_slots) : 0;
        if (!sm) return;
        uintptr_t arr = proc::rd<uintptr_t>(sm + o.slot_array);
        int n = arr ? proc::rd<int>(arr + 0x18) : 0;
        if (n <= 0 || n > 256) return;
        for (int i = 0; i < n; ++i) {
            uintptr_t s = proc::rd<uintptr_t>(arr + 0x20 + i * 0x8);
            if (!s) continue;
            int id = proc::rd<int>(s + o.slot_entityId);
            uintptr_t np = proc::rd<uintptr_t>(s + o.slot_nick);
            char buf[40]{};
            if (np) proc::rdBuf(np, buf, sizeof(buf) - 1);
            int role = proc::rd<int>(s + o.slot_role);
            if (role < 0 || role > 3) role = -1;
            out.emplace_back(id, std::string(buf) + "\x01" + std::to_string(role));
        }
    }

    inline Vec3 bone(uintptr_t ch, int idx) {
        uintptr_t sk = proc::rd<uintptr_t>(ch + o.ch_skeleton);
        if (!sk) return {};
        uintptr_t data = proc::rd<uintptr_t>(sk + 0x18);
        if (!data) return {};
        int stride = proc::rd<int>(sk + 0x14);
        int count = proc::rd<int>(sk + 0x10);
        if (idx >= count || stride <= 0) return {};
        uintptr_t b = data + 0x20 + (uintptr_t)idx * stride;
        return { proc::rd<float>(b), proc::rd<float>(b + 4), proc::rd<float>(b + 8) };
    }

    inline void snapshot(std::vector<Entity>& out, const Cam& c, int headBone) {
        out.clear();
        if (!battle) return;
        uintptr_t be = proc::rd<uintptr_t>(battle + o.b_entities);
        if (!be) return;
        uintptr_t dict = proc::rd<uintptr_t>(be + o.be_models);
        if (!dict) return;
        uintptr_t entries = proc::rd<uintptr_t>(dict + 0x18);
        int count = proc::rd<int>(dict + 0x20);
        if (!entries || count <= 0 || count > 512) return;

        std::vector<std::pair<int, std::string>> slots;
        readSlots(slots);

        for (int i = 0; i < count; ++i) {
            uintptr_t e = entries + (uintptr_t)i * 0x18;
            if (!proc::rd<int>(e)) continue;
            int id = proc::rd<int>(e + 0x8);
            uintptr_t ch = proc::rd<uintptr_t>(e + 0x10);
            if (!ch) continue;
            uintptr_t st = proc::rd<uintptr_t>(ch + o.ch_state);
            if (st && proc::rd<uintptr_t>(st + o.st_hidden)) continue;

            Entity ent{};
            ent.id = id;
            ent.pos = bone(ch, 0);
            ent.head = bone(ch, headBone);
            if (!ent.head.finite() || ent.head.len() < 0.01f) ent.head = ent.pos;
            if (!ent.pos.finite() || ent.pos.len() < 0.01f) continue;
            ent.dist = (ent.pos - c.pos).len();
            ent.inVehicle = proc::rd<int>(ch + o.ch_inVehicle) != 0;
            if (o.ch_health) {
                ent.hp = proc::rd<float>(ch + o.ch_health);
                ent.maxHp = o.ch_maxHealth ? proc::rd<float>(ch + o.ch_maxHealth) : 100.f;
            }
            for (auto& s : slots) {
                if (s.first != id) continue;
                size_t sep = s.second.find('\x01');
                if (sep != std::string::npos) {
                    ent.name = s.second.substr(0, sep);
                    ent.role = std::atoi(s.second.c_str() + sep + 1);
                }
                break;
            }
            out.push_back(std::move(ent));
        }
    }

    inline void setAim(int id) {
        if (!aimTarget) return;
        proc::wr<int>(aimTarget + o.aim_id, id);
        proc::wr<int>(aimTarget + o.aim_type, id ? 3 : 0);
    }

    inline void setFov(float fov) {
        if (!cam) return;
        uintptr_t st = proc::rd<uintptr_t>(cam + o.cam_state);
        if (st) proc::wr<float>(st + o.cs_fov, fov);
    }

    inline float getSens(bool aim) { return sens ? proc::rd<float>(sens + (aim ? o.sens_aim : o.sens_val)) : 1.f; }
    inline void setSens(bool aim, float v) { if (sens) proc::wr<float>(sens + (aim ? o.sens_aim : o.sens_val), v); }

} // namespace sdk