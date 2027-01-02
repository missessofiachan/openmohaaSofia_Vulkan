#include "../sofia_config.h"

#if USE_SOFIA_BALLISTICS

#include "g_sofia_ballistics.h"
#include "g_sofia_stealth.h"
#include "../qcommon/sofia_simple_zoom.h"
#include "../ai/g_sofia_ai.h"
#include "../../fgame/g_local.h"
#include "../../fgame/gamecvars.h"
#include "../../fgame/weaputils.h"
#include "../../fgame/weapon.h"
#include "../../fgame/player.h"

#define SOFIA_MAX_BULLETS 768
#define SOFIA_MAX_BLOOM_SLOTS 64

extern void BulletAttack_Stat(Entity *owner, Entity *target, trace_t *trace, Weapon *weap);

typedef struct {
    qboolean        active;
    SafePtr<Entity> owner;
    SafePtr<Weapon> weap;
    int             ownerNum;
    int             skipEntNum;
    float           pos[3];
    float           vel[3];
    float           muzzleSpeed;
    float           gravityScale;
    float           dragCoeff;
    float           distTraveled;
    float           falloffStartDist;
    float           falloffEndDist;
    float           minDamageRatio;
    float           penetrationPower;
    float           damage;
    float           knockback;
    int             bulletlarge;
    int             dflags;
    int             meansofdeath;
    int             penetrationsLeft;
    int             ricochetsLeft;
    int             firstHitDone;
    int             isTracer;
    float           tracerSpeed;
    int             expireTime;
} sofiaBullet_t;

typedef struct {
    int   entNum;
    int   lastTimeMs;
    float bloom01;
} sofiaBloomSlot_t;

static sofiaBullet_t    s_bullets[SOFIA_MAX_BULLETS];
static int              s_bulletHead = 0;
static sofiaBloomSlot_t s_bloomSlots[SOFIA_MAX_BLOOM_SLOTS];
static int              s_bloomHead = 0;

static cvar_t *s_g_sofiaBallistics            = NULL;
static cvar_t *s_g_sofiaBallisticsPlayer      = NULL;
static cvar_t *s_g_sofiaBallisticsAI          = NULL;
static cvar_t *s_g_sofiaBallisticsBloom       = NULL;
static cvar_t *s_g_sofiaBallisticsPenetration = NULL;
static cvar_t *s_g_sofiaBallisticsTracers     = NULL;

static void G_SofiaBallistics_EnsureCvars(void)
{
    if (!s_g_sofiaBallistics) {
        s_g_sofiaBallistics            = gi.Cvar_Get("g_sofiaBallistics", "1", CVAR_ARCHIVE);
        s_g_sofiaBallisticsPlayer      = gi.Cvar_Get("g_sofiaBallisticsPlayer", "1", CVAR_ARCHIVE);
        s_g_sofiaBallisticsAI          = gi.Cvar_Get("g_sofiaBallisticsAI", "1", CVAR_ARCHIVE);
        s_g_sofiaBallisticsBloom       = gi.Cvar_Get("g_sofiaBallisticsBloom", "1", CVAR_ARCHIVE);
        s_g_sofiaBallisticsPenetration = gi.Cvar_Get("g_sofiaBallisticsPenetration", "1", CVAR_ARCHIVE);
        s_g_sofiaBallisticsTracers     = gi.Cvar_Get("g_sofiaBallisticsTracers", "1", CVAR_ARCHIVE);
    }
}

void G_SofiaBallistics_Init(void)
{
    G_SofiaBallistics_EnsureCvars();
    G_SofiaBallistics_Reset();
}

void G_SofiaBallistics_Reset(void)
{
    memset(s_bullets, 0, sizeof(s_bullets));
    s_bulletHead = 0;
    memset(s_bloomSlots, 0, sizeof(s_bloomSlots));
    s_bloomHead = 0;
}

qboolean G_SofiaBallistics_IsEnabled(void)
{
    G_SofiaBallistics_EnsureCvars();
    return (s_g_sofiaBallistics && s_g_sofiaBallistics->integer != 0) ? qtrue : qfalse;
}

static float G_SofiaBallistics_UpdateBloom(int entNum, const sofiaBallisticProfile_t *prof)
{
    int               i;
    sofiaBloomSlot_t *slot = NULL;
    float             dtSec;

    for (i = 0; i < SOFIA_MAX_BLOOM_SLOTS; i++) {
        if (s_bloomSlots[i].entNum == entNum && s_bloomSlots[i].lastTimeMs > 0) {
            slot = &s_bloomSlots[i];
            break;
        }
    }
    if (!slot) {
        slot             = &s_bloomSlots[s_bloomHead % SOFIA_MAX_BLOOM_SLOTS];
        s_bloomHead++;
        slot->entNum     = entNum;
        slot->lastTimeMs = level.inttime;
        slot->bloom01    = 0.0f;
    }

    dtSec = (float)(level.inttime - slot->lastTimeMs) * 0.001f;
    if (dtSec < 0.0f) {
        dtSec = 0.0f;
    }
    slot->bloom01    = SofiaBallistics_DecayBloom(slot->bloom01, prof->bloomRecoveryRate, dtSec);
    slot->lastTimeMs = level.inttime;

    {
        float current = slot->bloom01;
        slot->bloom01 = SofiaBallistics_AddBloom(slot->bloom01, prof->bloomPerShot);
        return current;
    }
}

static float G_SofiaBallistics_GetGravity(void)
{
    return (sv_gravity && sv_gravity->value > 0.0f) ? sv_gravity->value : 800.0f;
}

static void G_SofiaBallistics_EmitImpactCGM(const trace_t *tr, Entity *ent, int bulletlarge, int bulletbits)
{
    vec3_t pos;
    VectorCopy(tr->endpos, pos);

    if (ent && ent != world && ent->edict && ent->edict->solid == SOLID_BBOX &&
        !(tr->contents & CONTENTS_CLAYPIDGEON)) {
        if (tr->surfaceFlags & MASK_SURF_TYPE) {
            gi.SetBroadcastVisible(pos, NULL);
            gi.MSG_StartCGM(BG_MapCGMToProtocol(g_protocol, CGM_BULLET_6));
            gi.MSG_WriteCoord(pos[0]);
            gi.MSG_WriteCoord(pos[1]);
            gi.MSG_WriteCoord(pos[2]);
            gi.MSG_WriteDir(const_cast<vec_t *>(tr->plane.normal));
            gi.MSG_WriteBits(bulletlarge, bulletbits);
            gi.MSG_EndCGM();
        } else if (ent->IsSubclassOfSentient()) {
            gi.SetBroadcastVisible(pos, NULL);
            gi.MSG_StartCGM(BG_MapCGMToProtocol(g_protocol, CGM_BULLET_8));
            gi.MSG_WriteCoord(pos[0]);
            gi.MSG_WriteCoord(pos[1]);
            gi.MSG_WriteCoord(pos[2]);
            gi.MSG_WriteDir(const_cast<vec_t *>(tr->plane.normal));
            gi.MSG_WriteBits(bulletlarge, bulletbits);
            gi.MSG_EndCGM();
        } else if (ent->edict->r.contents & CONTENTS_SOLID) {
            gi.SetBroadcastVisible(pos, NULL);
            gi.MSG_StartCGM(BG_MapCGMToProtocol(g_protocol, CGM_BULLET_7));
            gi.MSG_WriteCoord(pos[0]);
            gi.MSG_WriteCoord(pos[1]);
            gi.MSG_WriteCoord(pos[2]);
            gi.MSG_WriteDir(const_cast<vec_t *>(tr->plane.normal));
            gi.MSG_WriteBits(bulletlarge, bulletbits);
            gi.MSG_EndCGM();
        }
    } else if (!(tr->contents & CONTENTS_CLAYPIDGEON)) {
        gi.SetBroadcastVisible(pos, NULL);
        gi.MSG_StartCGM(BG_MapCGMToProtocol(g_protocol, CGM_BULLET_6));
        gi.MSG_WriteCoord(pos[0]);
        gi.MSG_WriteCoord(pos[1]);
        gi.MSG_WriteCoord(pos[2]);
        gi.MSG_WriteDir(const_cast<vec_t *>(tr->plane.normal));
        gi.MSG_WriteBits(bulletlarge, bulletbits);
        gi.MSG_EndCGM();
    }
}

qboolean G_SofiaBallistics_FireBullet(
    const Vector &start,
    const Vector &vBarrel,
    const Vector &dir,
    const Vector &right,
    const Vector &up,
    float         range,
    float         damage,
    int           bulletlarge,
    float         knockback,
    int           dflags,
    int           meansofdeath,
    const Vector &spread,
    int           count,
    Entity       *owner,
    int           iTracerFrequency,
    int          *piTracerCount,
    float         bulletthroughwood,
    float         bulletthroughmetal,
    Weapon       *weap,
    float         tracerspeed)
{
    sofiaWeaponId_t         wid = SOFIA_WEAPON_NONE;
    sofiaBallisticProfile_t prof;
    float                   grav;
    float                   bloom01 = 0.0f;
    float                   spreadRad;
    int                     ownerNum;
    int                     i;

    (void)range;
    (void)bulletthroughwood;
    (void)bulletthroughmetal;

    if (!G_SofiaBallistics_IsEnabled()) {
        return qfalse;
    }

    {
        int isPlayer = (owner && owner->IsSubclassOfPlayer()) ? 1 : 0;
        if (isPlayer && (!s_g_sofiaBallisticsPlayer || !s_g_sofiaBallisticsPlayer->integer)) {
            return qfalse;
        }
        if (!isPlayer && (!s_g_sofiaBallisticsAI || !s_g_sofiaBallisticsAI->integer)) {
            return qfalse;
        }
    }

    if (weap) {
        wid = SofiaWeaponRegistry_ResolveId(weap->getName().c_str());
        if (wid == SOFIA_WEAPON_NONE) {
            wid = SofiaWeaponRegistry_ResolveId(weap->model.c_str());
        }
    }
    prof = SofiaBallistics_GetWeaponProfile(wid);
    if (!prof.isBallistic) {
        return qfalse;
    }

    if (count > 63) {
        count = 63;
    }
    if (count <= 0) {
        count = 1;
    }

    if (!owner || owner->IsDead() || owner == world) {
        weap = NULL;
    }

    ownerNum = (owner && owner->edict) ? owner->entnum : ENTITYNUM_NONE;
    grav     = G_SofiaBallistics_GetGravity();

    if (s_g_sofiaBallisticsBloom && s_g_sofiaBallisticsBloom->integer) {
        float horizSpeed = 0.0f;
        int   isCrouched = 0;
        int   isZoomed   = 0;
        int   isAirborne = 0;
        int   isTurret   = (weap && weap->IsSubclassOfTurretGun()) ? 1 : 0;

        if (ownerNum != ENTITYNUM_NONE) {
            bloom01 = G_SofiaBallistics_UpdateBloom(ownerNum, &prof);
        }
        if (owner) {
            horizSpeed = sqrtf(owner->velocity[0] * owner->velocity[0] + owner->velocity[1] * owner->velocity[1]);
            isAirborne = (owner->groundentity == NULL && !isTurret) ? 1 : 0;
            if (owner->IsSubclassOfPlayer()) {
                Player *pl = (Player *)owner;
                isCrouched = (pl->client && (pl->client->ps.pm_flags & PMF_DUCKED)) ? 1 : 0;
                isZoomed   = pl->IsZoomed() ? 1 : 0;
            }
        }
        spreadRad = SofiaBallistics_ComputeSpreadRad(
            &prof, bloom01, horizSpeed, isCrouched, isZoomed, isAirborne, isTurret
        );
        if (owner && owner->IsSubclassOfPlayer() && !isZoomed) {
            Player *pl = (Player *)owner;
            if (pl->IsSofiaSimpleZoomed()) {
                spreadRad *= SofiaSimpleZoom_ClampSpreadMult(
                    g_sofiaZoomSpreadMult ? g_sofiaZoomSpreadMult->value : 0.75f
                );
            }
        }
        if (!owner || !owner->IsSubclassOfPlayer()) {
            spreadRad *= G_SofiaAI_GetSpreadMult(ownerNum);
        }
    } else {
        float avgSpread = (spread.x + spread.y) * 0.5f;
        spreadRad       = (range > 1.0f) ? (avgSpread / range) : 0.004f;
    }

    for (i = 0; i < count; i++) {
        sofiaBullet_t *b = &s_bullets[s_bulletHead % SOFIA_MAX_BULLETS];
        float          baseDir[3], rVec[3], uVec[3], shotDir[3];
        float          rx = grandom();
        float          ry = grandom();
        int            isTracer = 0;

        s_bulletHead++;

        baseDir[0] = dir.x;
        baseDir[1] = dir.y;
        baseDir[2] = dir.z;
        rVec[0]    = right.x;
        rVec[1]    = right.y;
        rVec[2]    = right.z;
        uVec[0]    = up.x;
        uVec[1]    = up.y;
        uVec[2]    = up.z;

        if (prof.zeroDist > 0.0f) {
            float zeroZ = SofiaBallistics_CalcZeroOffsetZ(prof.muzzleSpeed, grav, prof.gravityScale, prof.zeroDist);
            if (zeroZ > 0.0f) {
                float len;
                baseDir[2] += zeroZ / prof.zeroDist;
                len = sqrtf(baseDir[0] * baseDir[0] + baseDir[1] * baseDir[1] + baseDir[2] * baseDir[2]);
                if (len > 1e-4f) {
                    baseDir[0] /= len;
                    baseDir[1] /= len;
                    baseDir[2] /= len;
                }
            }
        }

        SofiaBallistics_ApplyPelletSpread(
            baseDir, rVec, uVec, spreadRad * prof.spreadScale, rx, ry, shotDir
        );

        if (iTracerFrequency && piTracerCount) {
            (*piTracerCount)++;
            if (*piTracerCount >= iTracerFrequency) {
                isTracer       = 1;
                *piTracerCount = 0;
            }
        } else if (prof.tracerCadence > 0 && ((s_bulletHead % prof.tracerCadence) == 0)) {
            isTracer = 1;
        }

        b->active           = qtrue;
        b->owner            = owner;
        b->weap             = weap;
        b->ownerNum         = ownerNum;
        b->skipEntNum       = ownerNum;
        b->pos[0]           = start.x;
        b->pos[1]           = start.y;
        b->pos[2]           = start.z;
        b->vel[0]           = shotDir[0] * prof.muzzleSpeed;
        b->vel[1]           = shotDir[1] * prof.muzzleSpeed;
        b->vel[2]           = shotDir[2] * prof.muzzleSpeed;
        b->muzzleSpeed      = prof.muzzleSpeed;
        b->gravityScale     = prof.gravityScale;
        b->dragCoeff        = prof.dragCoeff;
        b->distTraveled     = 0.0f;
        b->falloffStartDist = prof.falloffStartDist;
        b->falloffEndDist   = prof.falloffEndDist;
        b->minDamageRatio   = prof.minDamageRatio;
        b->penetrationPower = prof.penetrationPower;
        b->damage           = damage;
        b->knockback        = knockback;
        b->bulletlarge      = (g_protocol >= protocol_e::PROTOCOL_MOHTA_MIN) ? bulletlarge : (damage >= 41.0f ? 1 : 0);
        b->dflags           = dflags;
        b->meansofdeath     = meansofdeath;
        b->penetrationsLeft = 2;
        b->ricochetsLeft    = 1;
        b->firstHitDone     = 0;
        b->isTracer         = isTracer;
        b->tracerSpeed      = tracerspeed;
        b->expireTime       = level.inttime + (int)(prof.maxLifeSec * 1000.0f);
    }

    if (owner && owner->IsSubclassOfPlayer()) {
        const float muzzlePos[3] = {start.x, start.y, start.z};
        G_SofiaStealth_OnPlayerFire((int)wid);
        G_SofiaStealth_OnGunfire(ownerNum, muzzlePos, (int)wid);
    }

    if (g_gametype->integer == GT_SINGLE_PLAYER && weap) {
        weap->m_iNumShotsFired++;
        if (owner && owner->IsSubclassOfPlayer() && weap->IsSubclassOfTurretGun()) {
            Player *p = (Player *)owner;
            p->m_iNumShotsFired++;
        }
    }

    return qtrue;
}

void G_SofiaBallistics_Tick(void)
{
    float grav;
    float totalDt;
    int   steps;
    float stepDt;
    int   bulletbits;
    int   s, i;

    if (!G_SofiaBallistics_IsEnabled()) {
        return;
    }

    totalDt = level.frametime;
    if (totalDt <= 0.0f) {
        return;
    }
    if (totalDt > 0.1f) {
        totalDt = 0.1f;
    }

    steps  = (int)ceilf(totalDt / 0.025f);
    if (steps < 1) {
        steps = 1;
    }
    stepDt     = totalDt / (float)steps;
    grav       = G_SofiaBallistics_GetGravity();
    bulletbits = (g_protocol >= protocol_e::PROTOCOL_MOHTA_MIN) ? 2 : 1;

    for (s = 0; s < steps; s++) {
        for (i = 0; i < SOFIA_MAX_BULLETS; i++) {
            sofiaBullet_t *b = &s_bullets[i];
            float          nextPos[3];
            float          stepDx, stepDy, stepDz, stepDist, hitDist;
            trace_t        tr;
            Entity        *skipEnt;
            Entity        *ownerEnt;
            Entity        *hitEnt;

            if (!b->active) {
                continue;
            }
            if (level.inttime >= b->expireTime) {
                b->active = qfalse;
                continue;
            }

            SofiaBallistics_Step(
                b->pos, b->vel, stepDt, grav, b->gravityScale, b->dragCoeff, nextPos
            );

            stepDx   = nextPos[0] - b->pos[0];
            stepDy   = nextPos[1] - b->pos[1];
            stepDz   = nextPos[2] - b->pos[2];
            stepDist = sqrtf(stepDx * stepDx + stepDy * stepDy + stepDz * stepDz);

            skipEnt = (b->skipEntNum >= 0 && b->skipEntNum < MAX_GENTITIES) ? G_GetEntity(b->skipEntNum) : NULL;
            tr      = G_Trace(
                Vector(b->pos), vec_zero, vec_zero, Vector(nextPos),
                skipEnt, MASK_SHOT_TRIG, false, "SofiaBallistics", true
            );

            if (tr.fraction >= 1.0f) {
                if (b->isTracer && s == 0 && s_g_sofiaBallisticsTracers && s_g_sofiaBallisticsTracers->integer) {
                    gi.SetBroadcastVisible(b->pos, nextPos);
                    gi.MSG_StartCGM(BG_MapCGMToProtocol(g_protocol, CGM_BULLET_1));
                    gi.MSG_WriteCoord(b->pos[0]);
                    gi.MSG_WriteCoord(b->pos[1]);
                    gi.MSG_WriteCoord(b->pos[2]);
                    gi.MSG_WriteCoord(b->pos[0]);
                    gi.MSG_WriteCoord(b->pos[1]);
                    gi.MSG_WriteCoord(b->pos[2]);
                    gi.MSG_WriteCoord(nextPos[0]);
                    gi.MSG_WriteCoord(nextPos[1]);
                    gi.MSG_WriteCoord(nextPos[2]);
                    gi.MSG_WriteBits(b->bulletlarge, bulletbits);
                    if (g_protocol >= protocol_e::PROTOCOL_MOHTA_MIN) {
                        gi.MSG_WriteBits(0, 1);
                    }
                    gi.MSG_EndCGM();
                }
                b->distTraveled += stepDist;
                if (b->owner && b->owner->IsSubclassOfPlayer()) {
                    G_SofiaAI_OnBulletTrace(b->ownerNum, b->pos, nextPos);
                }
                b->pos[0] = nextPos[0];
                b->pos[1] = nextPos[1];
                b->pos[2] = nextPos[2];
                continue;
            }

            hitDist  = b->distTraveled + stepDist * tr.fraction;
            ownerEnt = b->owner ? (Entity *)b->owner : world;
            hitEnt   = tr.ent ? tr.ent->entity : NULL;

            if (hitEnt && hitEnt != world && hitEnt != ownerEnt) {
                const int hitEntNum = hitEnt->entnum;
                float dmgScale = SofiaBallistics_DistanceDamageScale(
                    hitDist, b->falloffStartDist, b->falloffEndDist, b->minDamageRatio
                );
                float hitDmg   = b->damage * dmgScale;
                Vector shotDir(b->vel[0], b->vel[1], b->vel[2]);
                shotDir.normalize();

                if (hitEnt->takedamage) {
                    if (g_gametype->integer == GT_SINGLE_PLAYER && !b->firstHitDone && b->weap) {
                        BulletAttack_Stat(ownerEnt, hitEnt, &tr, b->weap);
                        b->firstHitDone = 1;
                    }
                    hitEnt->Damage(
                        world, ownerEnt, hitDmg, tr.endpos, shotDir, tr.plane.normal,
                        b->knockback, b->dflags, b->meansofdeath, tr.location
                    );
                }

                G_SofiaBallistics_EmitImpactCGM(&tr, hitEnt, b->bulletlarge, bulletbits);
                if (SofiaBallistics_ContinuePastThinHit(tr.contents, tr.surfaceFlags, tr.endpos, b->vel, b->pos)) {
                    b->distTraveled = hitDist + 4.0f;
                    b->skipEntNum   = hitEntNum;
                    continue;
                }
                b->active = qfalse;
                continue;
            }

            /* World / brush impact: check shallow-angle ricochet & material penetration */
            b->distTraveled = hitDist;
            {
                float curSpeed = sqrtf(b->vel[0] * b->vel[0] + b->vel[1] * b->vel[1] + b->vel[2] * b->vel[2]);
                float shotDir[3];
                float norm[3];
                int   penEnabled = (s_g_sofiaBallisticsPenetration && s_g_sofiaBallisticsPenetration->integer) ? 1 : 0;

                if (curSpeed > 1.0f) {
                    shotDir[0] = b->vel[0] / curSpeed;
                    shotDir[1] = b->vel[1] / curSpeed;
                    shotDir[2] = b->vel[2] / curSpeed;
                } else {
                    shotDir[0] = 1.0f;
                    shotDir[1] = 0.0f;
                    shotDir[2] = 0.0f;
                }
                norm[0] = tr.plane.normal[0];
                norm[1] = tr.plane.normal[1];
                norm[2] = tr.plane.normal[2];

                G_SofiaBallistics_EmitImpactCGM(&tr, hitEnt, b->bulletlarge, bulletbits);

                if (penEnabled && b->ricochetsLeft > 0) {
                    float reflDir[3], newSpeed;
                    if (SofiaBallistics_EvalRicochet(shotDir, norm, tr.surfaceFlags, curSpeed, reflDir, &newSpeed)) {
                        b->ricochetsLeft--;
                        b->pos[0] = tr.endpos[0] + norm[0] * 1.5f;
                        b->pos[1] = tr.endpos[1] + norm[1] * 1.5f;
                        b->pos[2] = tr.endpos[2] + norm[2] * 1.5f;
                        b->vel[0] = reflDir[0] * newSpeed;
                        b->vel[1] = reflDir[1] * newSpeed;
                        b->vel[2] = reflDir[2] * newSpeed;
                        b->damage *= 0.70f;
                        continue;
                    }
                }

                {
                    int isThinPass = (tr.surfaceFlags & (SURF_GLASS | SURF_FOLIAGE | SURF_PAPER | SURF_PUDDLE)) ? 1 : 0;
                    int isGrill    = (tr.surfaceFlags & SURF_GRILL) ? 1 : 0;
                    if (penEnabled && (b->penetrationsLeft > 0 || isThinPass)) {
                        float maxDepth, speedMult, dmgMult;
                        if (SofiaBallistics_EvalPenetration(
                                tr.surfaceFlags, b->penetrationPower, curSpeed, &maxDepth, &speedMult, &dmgMult)) {
                            float probeEnd[3];
                            trace_t exitTr;
                            probeEnd[0] = tr.endpos[0] + shotDir[0] * (maxDepth + 2.0f);
                            probeEnd[1] = tr.endpos[1] + shotDir[1] * (maxDepth + 2.0f);
                            probeEnd[2] = tr.endpos[2] + shotDir[2] * (maxDepth + 2.0f);
                            exitTr      = G_Trace(
                                Vector(probeEnd), vec_zero, vec_zero, Vector(tr.endpos),
                                skipEnt, MASK_SHOT, false, "SofiaBallisticsPen", true
                            );
                            if (!exitTr.allsolid && exitTr.fraction < 1.0f) {
                                float penDx = exitTr.endpos[0] - tr.endpos[0];
                                float penDy = exitTr.endpos[1] - tr.endpos[1];
                                float penDz = exitTr.endpos[2] - tr.endpos[2];
                                G_SofiaBallistics_EmitImpactCGM(&exitTr, NULL, b->bulletlarge, bulletbits);
                                if (!isThinPass) {
                                    b->penetrationsLeft--;
                                }
                                b->distTraveled += sqrtf(penDx * penDx + penDy * penDy + penDz * penDz) + 2.0f;
                                b->pos[0] = exitTr.endpos[0] + shotDir[0] * 2.0f;
                                b->pos[1] = exitTr.endpos[1] + shotDir[1] * 2.0f;
                                b->pos[2] = exitTr.endpos[2] + shotDir[2] * 2.0f;
                                b->vel[0] *= speedMult;
                                b->vel[1] *= speedMult;
                                b->vel[2] *= speedMult;
                                b->damage *= dmgMult;
                                continue;
                            } else if ((isThinPass || isGrill) && !exitTr.allsolid) {
                                if (!isThinPass) {
                                    b->penetrationsLeft--;
                                }
                                b->distTraveled += 4.0f;
                                b->pos[0] = tr.endpos[0] + shotDir[0] * 4.0f;
                                b->pos[1] = tr.endpos[1] + shotDir[1] * 4.0f;
                                b->pos[2] = tr.endpos[2] + shotDir[2] * 4.0f;
                                b->vel[0] *= speedMult;
                                b->vel[1] *= speedMult;
                                b->vel[2] *= speedMult;
                                b->damage *= dmgMult;
                                continue;
                            }
                        }
                    }
                }

                b->active = qfalse;
            }
        }
    }
}

#endif /* USE_SOFIA_BALLISTICS */
