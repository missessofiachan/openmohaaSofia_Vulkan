#include "sofia_ai_sp_bridge.h"

bool SofiaAi_ShouldApplySpAim(const SofiaSpAimInput& in) {
    if (in.aiOff || in.scriptedSequence || in.mountedTurret ||
        in.forcedScriptAim || in.stealthUnalerted) {
        return false;
    }
    return in.combatAlert;
}
