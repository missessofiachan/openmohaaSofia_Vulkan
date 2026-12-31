#pragma once

struct SofiaSpAimInput {
    bool aiOff = false;
    bool scriptedSequence = false;
    bool mountedTurret = false;
    bool forcedScriptAim = false;
    bool stealthUnalerted = false;
    bool combatAlert = false;
};

bool SofiaAi_ShouldApplySpAim(const SofiaSpAimInput& in);