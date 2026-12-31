#include "playerbot.h"
/*
===========================================================================
Copyright (C) 2024 the OpenMoHAA team

This file is part of OpenMoHAA source code.

OpenMoHAA source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

OpenMoHAA source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with OpenMoHAA source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
// playerbot_master.cpp: Multiplayer bot system.

#include "g_local.h"
#include "actor.h"
#include "playerbot.h"
#include "consoleevent.h"
#include "debuglines.h"
#include "scriptexception.h"
#include "vehicleturret.h"
#include "weaputils.h"
#if USE_SOFIA_AI
#include "gamecvars.h"
#endif

BotManager botManager;

CLASS_DECLARATION(Listener, BotControllerManager, NULL) {
    {NULL, NULL}
};

CLASS_DECLARATION(Listener, BotManager, NULL) {
    {NULL, NULL}
};

void BotManager::Init()
{
#if USE_SOFIA_AI
    m_sofiaBlackboards[0].Reset();
    m_sofiaBlackboards[1].Reset();
#endif
    botControllerManager.Init();
}

void BotManager::Cleanup()
{
    botControllerManager.Cleanup();
#if USE_SOFIA_AI
    m_sofiaBlackboards[0].Reset();
    m_sofiaBlackboards[1].Reset();
#endif
}

void BotManager::Frame()
{
    botControllerManager.ThinkControllers();
}

void BotManager::BroadcastEvent(Entity *originator, Vector origin, int iType, float radius)
{
    Sentient      *ent;
    Actor         *act;
    Vector         delta;
    str            name;
    float          r2;
    float          dist2;
    int            i;
    int            iNumSentients;
    int            iAreaNum;
    BotController *controller;

    if (radius <= 0.0f) {
        radius = G_AIEventRadius(iType);
    }

    assert(originator);

    r2 = Square(radius);

    const Container<BotController *>& controllers = getControllerManager().getControllers();
    for (i = 1; i <= controllers.NumObjects(); i++) {
        controller = controllers.ObjectAt(i);
        ent        = controller->getControlledEntity();
        if (!ent || ent == originator || ent->deadflag) {
            continue;
        }

        delta = origin - ent->centroid;

        // dot product returns length squared
        dist2 = Square(delta);

        if (originator) {
            iAreaNum = originator->edict->r.areanum;
        } else {
            iAreaNum = gi.AreaForPoint(origin);
        }

        if (dist2 > r2) {
            continue;
        }

        if (iAreaNum != ent->edict->r.areanum && !gi.AreasConnected(iAreaNum, ent->edict->r.areanum)) {
            continue;
        }

#if USE_SOFIA_AI
        if (g_sofiaAiMP && g_sofiaAiMP->integer &&
            g_sofiaAiSquad && g_sofiaAiSquad->integer &&
            g_sofiaAiPerception && g_sofiaAiPerception->integer &&
            originator->IsSubclassOfSentient()) {
            Sentient *source = static_cast<Sentient *>(originator);
            if (source->m_Team != ent->m_Team) {
                const float threatPos[3] = {origin.x, origin.y, origin.z};
                GetSofiaBlackboard(ent->m_Team).PublishThreat(
                    originator->entnum, threatPos, level.inttime, radius);
            }
        }
#endif

        controller->NoticeEvent(origin, iType, originator, dist2, r2);
    }
}

BotControllerManager& BotManager::getControllerManager()
{
    return botControllerManager;
}

#if USE_SOFIA_AI
SofiaAiBlackboard& BotManager::GetSofiaBlackboard(int team)
{
    const bool isAxis = team == TEAM_AXIS || team == TEAM_GERMAN;
    return m_sofiaBlackboards[isAxis ? 1 : 0];
}
#endif
