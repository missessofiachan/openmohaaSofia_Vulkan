#ifndef G_SOFIA_BALLISTICS_H
#define G_SOFIA_BALLISTICS_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include "g_sofia_ballistics_math.h"

class Entity;
class Weapon;
class Vector;

#if USE_SOFIA_BALLISTICS
void     G_SofiaBallistics_Init(void);
void     G_SofiaBallistics_Reset(void);
void     G_SofiaBallistics_Tick(void);
qboolean G_SofiaBallistics_IsEnabled(void);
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
    float         tracerspeed);
#else
static inline void G_SofiaBallistics_Init(void) {}
static inline void G_SofiaBallistics_Reset(void) {}
static inline void G_SofiaBallistics_Tick(void) {}
static inline qboolean G_SofiaBallistics_IsEnabled(void) { return qfalse; }
static inline qboolean G_SofiaBallistics_FireBullet(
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
    (void)start;
    (void)vBarrel;
    (void)dir;
    (void)right;
    (void)up;
    (void)range;
    (void)damage;
    (void)bulletlarge;
    (void)knockback;
    (void)dflags;
    (void)meansofdeath;
    (void)spread;
    (void)count;
    (void)owner;
    (void)iTracerFrequency;
    (void)piTracerCount;
    (void)bulletthroughwood;
    (void)bulletthroughmetal;
    (void)weap;
    (void)tracerspeed;
    return qfalse;
}
#endif

#endif /* G_SOFIA_BALLISTICS_H */
