#ifndef G_SOFIA_RELOAD_CANCEL_H
#define G_SOFIA_RELOAD_CANCEL_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SOFIA_RELOAD_CANCEL_OFF    = 0,
    SOFIA_RELOAD_CANCEL_SWITCH = 1,
    SOFIA_RELOAD_CANCEL_FULL   = 2
} sofiaReloadCancelMode_t;

/* Match VM_ANIM_RELOAD (4), VM_ANIM_RELOAD_SINGLE (5), VM_ANIM_RELOAD_END (6) in bg_public.h */
#define SOFIA_VM_ANIM_RELOAD        4
#define SOFIA_VM_ANIM_RELOAD_SINGLE 5
#define SOFIA_VM_ANIM_RELOAD_END    6

static inline int SofiaReloadCancel_IsEligiblePlayer(
    int isHumanPlayer, int isDead, int onTurret, int inVehicle, int isBot )
{
    if ( !isHumanPlayer || isDead || onTurret || inVehicle || isBot ) {
        return 0;
    }
    return 1;
}

static inline int SofiaReloadCancel_AllowSwitchCancel( int mode )
{
    return ( mode >= SOFIA_RELOAD_CANCEL_SWITCH ) ? 1 : 0;
}

static inline int SofiaReloadCancel_AllowSprintCancel( int mode, int sprintActive )
{
    return ( mode >= SOFIA_RELOAD_CANCEL_FULL && sprintActive ) ? 1 : 0;
}

static inline int SofiaReloadCancel_AllowSingleFireCancel(
    int mode, int isSingleRoundReload, int ammoInClip )
{
    return ( mode >= SOFIA_RELOAD_CANCEL_FULL && isSingleRoundReload && ammoInClip > 0 ) ? 1 : 0;
}

static inline int SofiaReloadCancel_IsReloadAnim( int vmAnim )
{
    return ( vmAnim == SOFIA_VM_ANIM_RELOAD ||
             vmAnim == SOFIA_VM_ANIM_RELOAD_SINGLE ||
             vmAnim == SOFIA_VM_ANIM_RELOAD_END ) ? 1 : 0;
}

static inline int SofiaReloadCancel_ShouldStopReloadSound(
    int prevVmAnim, int newVmAnim, int weaponChanged, float prevAnimTime, float prevAnimLen )
{
    if ( !SofiaReloadCancel_IsReloadAnim( prevVmAnim ) ) {
        return 0;
    }
    if ( weaponChanged ) {
        return 1;
    }
    if ( !SofiaReloadCancel_IsReloadAnim( newVmAnim ) ) {
        if ( prevAnimLen <= 0.0f || prevAnimTime < ( prevAnimLen - 0.05f ) ) {
            return 1;
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif /* G_SOFIA_RELOAD_CANCEL_H */
