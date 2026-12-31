Subsystem Deep Dive: The How & Why
1. sofia_ai_aim — Priority Aim Arbitrator & Ballistic Lead

    Why: When combat, movement, and idle scanning each write directly to desired view angles, bots twitch between targets on consecutive frames. Separately, if your fork enables physical projectiles with gravity drop and muzzle velocity, hitscan-style aiming makes bots shoot behind moving targets and under-aim at long range.

    How:

        Every behavior submits a timed AimRequest into an 8-slot priority array (Idle, LookAround, FollowPath, SoundCheck, HoldCorner, Combat, Critical, Scripted).

        Resolve() runs once per bot tick and picks the highest unexpired tier, automatically falling back to lower tiers when a higher request expires.

        Angles are slewed along the shortest arc across the ±180° yaw seam at a priority-appropriate turn rate (deg/s), with deterministic sinusoidal micro-sway so bots do not stay pixel-locked.

        ComputeLeadPosition() solves the quadratic intercept equation for target velocity and projectile speed (clamped by maxLeadSec), and extending it with parabolic drop (+0.5 * g * t² on Z) handles real-world WWII arcs.

        AngularErrorDeg() gates firing so bots wait until their crosshair actually catches up before pulling the trigger.

2. sofia_ai_sensory — Memory, Reaction Delay & Reflexes

    Why: Frame-1 snap-shooting feels unfair and unnatural, while instant amnesia makes ducking behind cover feel like turning invisible.

    How:

        A fixed 64-slot ring/table tracks each entity's lastKnownPos, lastKnownVel, firstSeenMs, lastSeenMs, currentlyVisible, and threatScore.

        When a target transitions from unseen to visible, reactionReadyMs is set to nowMs + baseReactionMs + (fovAngleDeg * anglePenaltyMs). An enemy peeking dead-center gets engaged quickly; a flanker off-axis buys realistic extra milliseconds.

        Gunfire, explosions, and footsteps register via UpdateSound() so idle bots turn toward off-screen fights (AimPriority::SoundCheck).

        Damage/near-miss events trigger a reflex threat vector with a brief shock delay so bots react to flanking fire instead of ignoring it or snapping instantly.

        When a visible target breaks LOS, SelectHoldCornerTarget() keeps returning its last known position for g_sofiaAiMemoryMs (default 4500 ms), driving corner pre-aiming and brief suppressive bursts.

3. sofia_ai_tactics — WWII Weapon Micro-Tactics & Safety

    Why: A soldier carrying a Kar98k should not fight like someone carrying a Thompson or a Bazooka. Treating every weapon identically causes snipers to rush doorways, SMGs to tap slowly across open fields, and AT bots to blow themselves up on doorframes.

    How:

        Maps weapons into WWII archetypes (BoltRifle, SemiRifle, SMG, AssaultLMG, Sniper, Shotgun, RocketAT, Pistol, Grenade).

        Each archetype drives engagement range bands, burst cadence (short controlled bursts for SMGs/LMGs; steady aimed shots for bolt-actions/snipers), and stance/movement choices (HoldAndCrouch, StrafeWeave, AdvanceToRange, FallBackReload, PeekCorner).

        RocketAT adds minimum safe distance and forward-clearance checks plus slight foot/floor aiming for splash damage.

        A friendly-fire cone check evaluates nearby ally positions against the muzzle-to-target segment, returning HoldFireAndSidestep instead of shooting teammates in the back.

4. sofia_ai_stuck — Escalating Stuck Recovery

    Why: OpenMoHAA's runtime Recast/Detour navmesh solves static map geometry out of the box, but it cannot predict every parked vehicle, half-open door, or teammate standing in a narrow doorway.

    How:

        Samples horizontal displacement every ~200 ms only when the agent intends to move (wantsToMove == true).

        Escalates through a deterministic ladder: alternating sidestep strafe (~400 ms) → jump/crouch (~850 ms) → reverse and force a fresh Detour repath (~1500 ms) → push the unreachable goal into a 10-second per-agent cooldown blacklist (~2500 ms).

        In single-player, sofia_ai_sp_bridge only ticks this during active combat pathing so actors holding cover nodes or waiting on script triggers never randomly jump or sidestep out of position.

5. sofia_ai_blackboard — Omni-Bot Role Caps & F.E.A.R. Squad Coordination

    Why: Independent bots with identical heuristics converge on the exact same shortest path, stacking doorways and wasting grenades simultaneously.

    How:

        Objective/lane user caps: Limits how many bots on a team can claim the same bomb site, flag, or chokepoint at once (MaxUsersInUse), plus a randomized backoff delay when a path fails.

        Suppress-and-flank roles: Splits squads engaging the same enemy cluster into Suppress (pin last known cover) and Flank (offset left/right approach vectors).

        Single-thrower grenade coordinator: Enforces a per-team global cooldown and per-zone cooldown so only one bot/actor flushes a hidden camper with a grenade instead of throwing four at once.

        Radio/shout threat sharing: Shares confirmed sightings within a realistic radius after a short communication lag (~400 ms), creating cohesive squad reactions without omniscient map hacks.

Why Single-Player Needs Extra Guardrails (sofia_ai_sp_bridge)

Allied Assault, Spearhead, and Breakthrough rely heavily on Morpheus .scr level scripts for set-pieces (Omaha Beach, MG42 nests, cutscenes) and undercover/disguise missions. The SP bridge enforces three rules:

    AimPriority::Scripted always wins: Forced script aims, cutscenes, ai_off, and mounted turrets bypass AI slewing and overrides.

    Native stealth stays authoritative: Disguise and papers-check logic runs untouched until an Actor enters active combat alert; SofiaAiSensory enhances combat, not premature detection.

    Independent kill switch: If a specific expansion script behaves strangely, g_sofiaAiSP 0 disables SP enhancements immediately without affecting MP bots.