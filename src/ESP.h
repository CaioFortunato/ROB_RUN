#pragma once
#include "SDK.h"
#include "Config.h"
#include <vector>

void drawESP(const Cam& c, const std::vector<sdk::Entity>& ents, int localId);
void drawMenu(bool& running);