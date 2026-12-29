#ifndef CL_SOFIA_DISCORD_TABLES_MOHAA_H
#define CL_SOFIA_DISCORD_TABLES_MOHAA_H

#include <string.h>

typedef struct {
    const char *map;
    const char *title;
} sofiaMohaaMapEntry_t;

static const sofiaMohaaMapEntry_t s_sofiaMohaaMapTable[] = {
    /* Allied Assault (main) */
    { "m1l1",   "Arzew — Lighting the Torch" },
    { "m1l2a",  "Arzew — Rescue the Agent" },
    { "m1l2b",  "Arzew — Airfield Escape" },
    { "m1l3a",  "Arzew — Coastal Gun" },
    { "m1l3b",  "Arzew — Lighthouse" },
    { "m2l1",   "Trondheim — Scuttling the U-529" },
    { "m2l2a",  "Trondheim — U-Boat Pen" },
    { "m2l2b",  "Trondheim — Naxos Radar" },
    { "m2l2c",  "Trondheim — Dockside Escape" },
    { "m2l3",   "Trondheim — Escape" },
    { "m3l1a",  "Omaha Beach — Landing" },
    { "m3l1b",  "Omaha Beach — Bunker Assault" },
    { "m3l2",   "Bocage — Sniper's Nest" },
    { "m3l3",   "Nebelwerfer Hunt" },
    { "m4l0",   "Normandy — Command Post" },
    { "m4l1",   "Normandy — Behind Enemy Lines" },
    { "m4l2",   "Normandy — Manor House" },
    { "m4l3",   "Normandy — King Tiger" },
    { "m5l1a",  "Brittany — Sniper's Last Stand" },
    { "m5l1b",  "Brittany — City Hall" },
    { "m5l2a",  "Brest — The Bridge" },
    { "m5l2b",  "Brest — Trainyard" },
    { "m5l3",   "Brest — King Tiger Convoy" },
    { "m6l1a",  "Schmerzen — Snowbound" },
    { "m6l1b",  "Schmerzen — Heavy Water" },
    { "m6l1c",  "Schmerzen — Mustard Gas" },
    { "m6l2a",  "Schmerzen — Fort Schmerzen" },
    { "m6l2b",  "Schmerzen — Inner Compound" },
    { "m6l3a",  "Schmerzen — Escape" },
    { "m6l3b",  "Schmerzen — Train Escape" },
    { "m6l3c",  "Schmerzen — Final Run" },
    { "m6l3d",  "Schmerzen — Bridge Demolition" },
    { "m6l3e",  "Schmerzen — End of the Line" },

    /* Spearhead (mainta) */
    { "t1l1",   "Normandy — Operation Overlord" },
    { "t1l2",   "Normandy — Farmstead" },
    { "t1l3",   "Normandy — AA Guns" },
    { "t2l1",   "Bastogne — Ardennes Forest" },
    { "t2l2",   "Bastogne — Outskirts" },
    { "t2l3",   "Bastogne — Town Defense" },
    { "t3l1",   "Berlin — Railway Station" },
    { "t3l2",   "Berlin — Reichstag Approach" },
    { "t3l3",   "Berlin — Bridge & Escape" },

    /* Breakthrough (maintt) */
    { "e1l1",   "Kasserine Pass — Desert Ambush" },
    { "e1l2",   "Bizerte — Airfield" },
    { "e1l3",   "Bizerte — Harbor" },
    { "e2l1",   "Gela — Sicily Landing" },
    { "e2l2",   "Palermo — Mountain Pass" },
    { "e2l3",   "Messina — Coastal Battery" },
    { "e3l1",   "Monte Cassino — Abbey" },
    { "e3l2",   "Anzio — Beachhead" },
    { "e3l3",   "Monte Battaglia — Ridge" },
    { "e3l4",   "Po Valley — Final Push" },

    /* Multiplayer */
    { "mohdm1", "Southern France (DM)" },
    { "mohdm2", "Destroyed Village (DM)" },
    { "mohdm3", "Remagen (DM)" },
    { "mohdm4", "The Crossroads (DM)" },
    { "mohdm5", "Snowy Park (DM)" },
    { "mohdm6", "Stalingrad (DM)" },
    { "mohdm7", "Algiers (DM)" },
    { "obj_team1", "The Hunt (OBJ)" },
    { "obj_team2", "V2 Rocket Facility (OBJ)" },
    { "obj_team3", "Omaha Beach (OBJ)" },
    { "obj_team4", "The Bridge (OBJ)" },
};

static inline const char *SofiaDiscord_FormatGameTitle( int targetGame ) {
    switch ( targetGame ) {
    case 1:  return "MOHAA: Spearhead";
    case 2:  return "MOHAA: Breakthrough";
    default: return "MOHAA: Allied Assault";
    }
}

static inline const char *SofiaDiscord_LookupMapTitle( const char *mapname ) {
    size_t i;
    if ( !mapname || !mapname[0] ) {
        return "Main Menu";
    }
    /* Strip leading directory (e.g. "maps/" or "obj/") */
    const char *base = strrchr( mapname, '/' );
    if ( base && base[1] ) {
        mapname = base + 1;
    }
    for ( i = 0; i < sizeof( s_sofiaMohaaMapTable ) / sizeof( s_sofiaMohaaMapTable[0] ); i++ ) {
        if ( !Q_stricmp( mapname, s_sofiaMohaaMapTable[i].map ) ) {
            return s_sofiaMohaaMapTable[i].title;
        }
    }
    return mapname;
}

static inline const char *SofiaDiscord_FormatDifficulty( int skill ) {
    switch ( skill ) {
    case 0:  return "Easy";
    case 2:  return "Hard";
    default: return "Medium";
    }
}

#endif /* CL_SOFIA_DISCORD_TABLES_MOHAA_H */
