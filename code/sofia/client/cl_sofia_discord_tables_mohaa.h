#ifndef CL_SOFIA_DISCORD_TABLES_MOHAA_H
#define CL_SOFIA_DISCORD_TABLES_MOHAA_H

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../qcommon/sofia_weapon_registry.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOFIA_RPC_STR_MAX 128

#define MAP_FLAG_NONE       0u
#define MAP_FLAG_UNDERCOVER (1u << 0)
#define MAP_FLAG_TANK       (1u << 1)
#define MAP_FLAG_VEHICLE    (1u << 2)
#define MAP_FLAG_AIRBORNE   (1u << 3)
#define MAP_FLAG_BRIEFING   (1u << 4)
#define MAP_FLAG_CREDITS    (1u << 5)
#define MAP_FLAG_MP         (1u << 6)

typedef struct {
    const char  *map;
    const char  *mission_group;
    const char  *level_name;
    const char  *location_year;
    const char  *protagonist;
    const char  *theater_emoji;
    const char  *theater_asset_key;
    unsigned int flags;
    const char  *vehicle_label;
} sofiaMohaaMapEntry_t;

typedef struct {
    const char *stem;
    const char *short_official;
    const char *full_official;
    const char *emoji;
    const char *asset_key;
    int         is_turret;
    int         is_undercover_item;
    int         is_mine_detector;
} sofiaMohaaWeaponEntry_t;

typedef struct {
    int  conn_state;      /* 0 = menu, 1 = loading, 2 = active */
    int  target_game;     /* 0 = AA (main), 1 = Spearhead (mainta), 2 = Breakthrough (maintt) */
    int  gametype;        /* 0 = SP, 1..6 = MP */
    int  skill;           /* 0 = Easy, 1 = Medium, 2 = Hard */
    int  health;
    int  vehicle_health;
    int  team;            /* TEAM_NONE..TEAM_AXIS */
    int  kills;
    int  is_paused;
    int  is_dead;
    int  is_spectating;
    int  is_turret;
    int  is_vehicle;
    int  player_count;
    int  max_clients;
    int  use_emojis;
    int  show_server;
    int  historical_no4t; /* 1 = Lee-Enfield No. 4 (T), 0 = Enfield L42A1 */
    char mapname[64];
    char world_message[128];
    char weapon_raw[64];
    char hostname[128];
} sofiaDiscordSnapshot_t;

typedef struct {
    char details[SOFIA_RPC_STR_MAX + 1];
    char state[SOFIA_RPC_STR_MAX + 1];
    char large_image[64];
    char large_text[SOFIA_RPC_STR_MAX + 1];
    char small_image[64];
    char small_text[SOFIA_RPC_STR_MAX + 1];
    int  party_size;
    int  party_max;
} sofiaDiscordPresence_t;

/* --------------------------------------------------------------------------
 * Portable String & UTF-8 Utilities
 * -------------------------------------------------------------------------- */

static inline int SofiaDiscord_StrCaseCmp( const char *a, const char *b ) {
    if ( a == b ) return 0;
    if ( !a ) return -1;
    if ( !b ) return 1;
    while ( *a && *b ) {
        int ca = tolower( (unsigned char)*a );
        int cb = tolower( (unsigned char)*b );
        if ( ca != cb ) return ca - cb;
        a++;
        b++;
    }
    return tolower( (unsigned char)*a ) - tolower( (unsigned char)*b );
}

static inline void SofiaDiscord_CopyStr( char *dst, size_t dstSize, const char *src ) {
    size_t i = 0;
    if ( !dst || dstSize == 0 ) return;
    if ( !src ) {
        dst[0] = '\0';
        return;
    }
    while ( i + 1 < dstSize && src[i] != '\0' ) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static inline void SofiaDiscord_TruncateUtf8( char *str, size_t maxBytes ) {
    size_t len;
    if ( !str ) return;
    len = strlen( str );
    if ( len <= maxBytes ) return;
    len = maxBytes;
    while ( len > 0 && ( (unsigned char)str[len] & 0xC0u ) == 0x80u ) {
        len--;
    }
    str[len] = '\0';
}

static inline void SofiaDiscord_SanitizeString( const char *in, char *out, size_t outSize ) {
    size_t j = 0;
    if ( !out || outSize == 0 ) return;
    if ( !in ) {
        out[0] = '\0';
        return;
    }
    while ( *in && j + 1 < outSize ) {
        if ( in[0] == '^' ) {
            if ( in[1] == '^' ) {
                out[j++] = '^';
                in += 2;
                continue;
            }
            if ( in[1] >= '0' && in[1] <= '9' ) {
                in += 2;
                continue;
            }
        }
        if ( (unsigned char)*in < 0x20u || (unsigned char)*in == 0x7Fu ) {
            in++;
            continue;
        }
        out[j++] = *in++;
    }
    out[j] = '\0';
    /* Trim trailing whitespace */
    while ( j > 0 && ( out[j - 1] == ' ' || out[j - 1] == '\t' ) ) {
        out[--j] = '\0';
    }
}

static inline void SofiaDiscord_EscapeJson( const char *in, char *out, size_t outSize ) {
    size_t j = 0;
    if ( !out || outSize == 0 ) return;
    if ( !in ) {
        out[0] = '\0';
        return;
    }
    while ( *in && j + 2 < outSize ) {
        unsigned char c = (unsigned char)*in++;
        if ( c == '"' || c == '\\' ) {
            out[j++] = '\\';
            out[j++] = (char)c;
        } else if ( c == '\n' ) {
            out[j++] = '\\';
            out[j++] = 'n';
        } else if ( c == '\r' ) {
            out[j++] = '\\';
            out[j++] = 'r';
        } else if ( c == '\t' ) {
            out[j++] = '\\';
            out[j++] = 't';
        } else if ( c < 0x20u || c == 0x7Fu ) {
            if ( j + 6 < outSize ) {
                snprintf( out + j, outSize - j, "\\u%04x", (unsigned int)c );
                j += 6;
            } else {
                break;
            }
        } else {
            out[j++] = (char)c;
        }
    }
    out[j] = '\0';
}

static inline void SofiaDiscord_NormalizeMapName( const char *raw, char *out, size_t outSize ) {
    const char *base;
    size_t      len;
    size_t      i;
    if ( !out || outSize == 0 ) return;
    if ( !raw || !raw[0] ) {
        out[0] = '\0';
        return;
    }
    base = raw;
    for ( i = 0; raw[i]; i++ ) {
        if ( raw[i] == '/' || raw[i] == '\\' ) {
            base = raw + i + 1;
        }
    }
    len = strlen( base );
    if ( len > 4 && SofiaDiscord_StrCaseCmp( base + len - 4, ".bsp" ) == 0 ) {
        len -= 4;
    }
    if ( len >= outSize ) {
        len = outSize - 1;
    }
    for ( i = 0; i < len; i++ ) {
        out[i] = (char)tolower( (unsigned char)base[i] );
    }
    out[len] = '\0';
}

static inline void SofiaDiscord_PrettifyStem( const char *stem, char *out, size_t outSize ) {
    size_t i = 0;
    int    capNext = 1;
    if ( !out || outSize == 0 ) return;
    if ( !stem || !stem[0] ) {
        out[0] = '\0';
        return;
    }
    while ( *stem && i + 1 < outSize ) {
        char c = *stem++;
        if ( c == '_' || c == '-' ) {
            if ( i > 0 && out[i - 1] != ' ' ) {
                out[i++] = ' ';
            }
            capNext = 1;
        } else if ( capNext ) {
            out[i++] = (char)toupper( (unsigned char)c );
            capNext = 0;
        } else {
            out[i++] = c;
        }
    }
    out[i] = '\0';
}

/* --------------------------------------------------------------------------
 * Stock Map Metadata Table (AA, Spearhead, Breakthrough, MP)
 * -------------------------------------------------------------------------- */

static const sofiaMohaaMapEntry_t s_sofiaMohaaMapTable[] = {
    /* Allied Assault (main) — Lt. Mike Powell */
    { "training",  "Basic Training",         "Basic Training (Camp Toccoa)",          "Camp Toccoa, 1942",       "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_NONE,       NULL },

    /* M1: Lighting the Torch (Arzew, Nov 1942) 🏜️ */
    { "m1l1",      "Lighting the Torch",     "Rangers Lead the Way",                  "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_NONE,       NULL },
    { "m1l2a",     "Lighting the Torch",     "The Rescue Mission",                    "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_NONE,       NULL },
    { "m1l2b",     "Lighting the Torch",     "Sabotage the Motorpool",                "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_NONE,       NULL },
    { "m1l3a",     "Lighting the Torch",     "Desert Road",                           "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_VEHICLE,    "Jeep Gunner" },
    { "m1l3b",     "Lighting the Torch",     "Grounding the Airfield",                "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_VEHICLE,    "Jeep Gunner" },
    { "m1l3c",     "Lighting the Torch",     "Lighthouse",                            "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_NONE,       NULL },

    /* M2: Scuttling the U-529 (Trondheim, Feb 1943) ❄️ */
    { "m2l1",      "Scuttling the U-529",    "Secret Documents of the Kriegsmarine",  "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xE2\x9D\x84\xEF\xB8\x8F",     "theater_winter",   MAP_FLAG_NONE,       NULL },
    { "m2l2a",     "Scuttling the U-529",    "Naxos Prototype",                       "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xE2\x9D\x84\xEF\xB8\x8F",     "theater_winter",   MAP_FLAG_UNDERCOVER, NULL },
    { "m2l2b",     "Scuttling the U-529",    "Inside the U-529",                      "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xE2\x9D\x84\xEF\xB8\x8F",     "theater_winter",   MAP_FLAG_UNDERCOVER, NULL },
    { "m2l2c",     "Scuttling the U-529",    "Cover Blown",                           "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xE2\x9D\x84\xEF\xB8\x8F",     "theater_winter",   MAP_FLAG_UNDERCOVER, NULL },
    { "m2l3",      "Scuttling the U-529",    "Escape from Trondheim",                 "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xE2\x9D\x84\xEF\xB8\x8F",     "theater_winter",   MAP_FLAG_NONE,       NULL },

    /* M3: Operation Overlord (Normandy, Jun 1944) 🌊 */
    { "m3l1a",     "Operation Overlord",     "Omaha Beach: The Landing",              "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m3l1b",     "Operation Overlord",     "Inside the Bunker",                     "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m3l2",      "Operation Overlord",     "Battle in the Bocage",                  "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m3l3",      "Operation Overlord",     "The Nebelwerfer Hunt",                  "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },

    /* M4: Behind Enemy Lines (Normandy, Jun 1944) 🌊 */
    { "m4l0",      "Behind Enemy Lines",     "Farm House (Secret Map)",               "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m4l1",      "Behind Enemy Lines",     "Rendezvous with the Resistance",        "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m4l2",      "Behind Enemy Lines",     "Diverting the Enemy",                   "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },
    { "m4l3",      "Behind Enemy Lines",     "The Command Post",                      "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8C\x8A",             "theater_normandy", MAP_FLAG_NONE,       NULL },

    /* M5: Day of the Tiger (Brittany, Aug 1944) 🪖 */
    { "m5l1a",     "Day of the Tiger",       "Sniper's Last Stand: Outskirts",        "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\xAA\x96",             "theater_brittany", MAP_FLAG_NONE,       NULL },
    { "m5l1b",     "Day of the Tiger",       "Sniper's Last Stand: City Hall",        "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\xAA\x96",             "theater_brittany", MAP_FLAG_NONE,       NULL },
    { "m5l2a",     "Day of the Tiger",       "Destroyed Village",                     "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\xAA\x96",             "theater_brittany", MAP_FLAG_NONE,       NULL },
    { "m5l2b",     "Day of the Tiger",       "Country Road",                          "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\xAA\x96",             "theater_brittany", MAP_FLAG_TANK,       "King Tiger" },
    { "m5l3",      "Day of the Tiger",       "The Bridge",                            "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\xAA\x96",             "theater_brittany", MAP_FLAG_TANK,       "King Tiger" },

    /* M6: Return to Fort Schmerzen (Germany, Jan 1945) 🌲 */
    { "m6l1a",     "Return to Fort Schmerzen", "Siegfried Forest: Flak Guns",         "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l1b",     "Return to Fort Schmerzen", "Bunker Hill",                         "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l1c",     "Return to Fort Schmerzen", "Die Sturmgewehr",                     "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_UNDERCOVER, NULL },
    { "m6l2a",     "Return to Fort Schmerzen", "Communications Blackout",             "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l2b",     "Return to Fort Schmerzen", "The Schmerzen Express",               "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_VEHICLE,    "Armored Train" },
    { "m6l3a",     "Return to Fort Schmerzen", "Storming Fort Schmerzen",             "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l3b",     "Return to Fort Schmerzen", "Inner Facility",                      "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l3c",     "Return to Fort Schmerzen", "Chemical Plant",                      "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l3d",     "Return to Fort Schmerzen", "Final Run",                           "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },
    { "m6l3e",     "Return to Fort Schmerzen", "Conclusion",                          "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8C\xB2",             "theater_forest",   MAP_FLAG_NONE,       NULL },

    /* Meta Maps */
    { "briefing1", "Lighting the Torch",       "Mission Briefing",                    "Arzew, Nov 1942",         "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "briefing2", "Scuttling the U-529",      "Mission Briefing",                    "Trondheim, Feb 1943",     "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "briefing3", "Operation Overlord",       "Mission Briefing",                    "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "briefing4", "Behind Enemy Lines",       "Mission Briefing",                    "Normandy, Jun 1944",      "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "briefing5", "Day of the Tiger",         "Mission Briefing",                    "Brittany, Aug 1944",      "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "briefing6", "Return to Fort Schmerzen", "Mission Briefing",                    "Germany, Jan 1945",       "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_BRIEFING,   NULL },
    { "credits",   "Allied Assault",           "End Credits",                         "1942-1945",               "Lt. Mike Powell", "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "theater_menu",     MAP_FLAG_CREDITS,    NULL },

    /* Spearhead (mainta) — Sgt. Jack Barnes */
    { "t1l1",      "Operation Neptune",        "Normandy",                            "Normandy, Jun 1944",      "Sgt. Jack Barnes", "\xF0\x9F\xAA\x82",            "theater_airborne", MAP_FLAG_AIRBORNE,   NULL },
    { "t1l2",      "Operation Neptune",        "Lock and Load",                       "Normandy, Jun 1944",      "Sgt. Jack Barnes", "\xF0\x9F\xAA\x82",            "theater_airborne", MAP_FLAG_NONE,       NULL },
    { "t1l3",      "Operation Neptune",        "The Hunt Begins",                     "Normandy, Jun 1944",      "Sgt. Jack Barnes", "\xF0\x9F\xAA\x82",            "theater_airborne", MAP_FLAG_VEHICLE,    "Truck" },
    { "t2l1",      "Battle of the Bulge",      "Bastogne",                            "Ardennes, Dec 1944",      "Sgt. Jack Barnes", "\xE2\x9D\x84\xEF\xB8\x8F",    "theater_winter",   MAP_FLAG_NONE,       NULL },
    { "t2l2",      "Battle of the Bulge",      "Top of the Mountain",                 "Ardennes, Dec 1944",      "Sgt. Jack Barnes", "\xE2\x9D\x84\xEF\xB8\x8F",    "theater_winter",   MAP_FLAG_VEHICLE,    "Truck" },
    { "t2l3",      "Battle of the Bulge",      "Under Attack",                        "Ardennes, Dec 1944",      "Sgt. Jack Barnes", "\xE2\x9D\x84\xEF\xB8\x8F",    "theater_winter",   MAP_FLAG_NONE,       NULL },
    { "t2l4",      "Battle of the Bulge",      "A Quiet Little Town",                 "Ardennes, Dec 1944",      "Sgt. Jack Barnes", "\xE2\x9D\x84\xEF\xB8\x8F",    "theater_winter",   MAP_FLAG_NONE,       NULL },
    { "t3l1",      "The Battle of Berlin",     "Berlin",                              "Berlin, Apr 1945",        "Sgt. Jack Barnes", "\xF0\x9F\x9A\xA9",            "theater_berlin",   MAP_FLAG_TANK,       "T-34" },
    { "t3l2",      "The Battle of Berlin",     "Return",                              "Berlin, Apr 1945",        "Sgt. Jack Barnes", "\xF0\x9F\x9A\xA9",            "theater_berlin",   MAP_FLAG_TANK,       "T-34" },

    /* Breakthrough (maintt) — Sgt. John Baker */
    { "e1l1",      "Operation Torch",          "Battle of Kasserine Pass I",          "Tunisia, 1943",           "Sgt. John Baker", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_VEHICLE,    "Halftrack" },
    { "e1l2",      "Operation Torch",          "Battle of Kasserine Pass II",         "Tunisia, 1943",           "Sgt. John Baker", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_NONE,       NULL },
    { "e1l3",      "Operation Torch",          "Bizerte Canal",                       "Tunisia, 1943",           "Sgt. John Baker", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_UNDERCOVER, NULL },
    { "e1l4",      "Operation Torch",          "Bizerte Harbor",                      "Tunisia, 1943",           "Sgt. John Baker", "\xF0\x9F\x8F\x9C\xEF\xB8\x8F", "theater_africa",   MAP_FLAG_UNDERCOVER, NULL },
    { "e2l1",      "Operation Husky",          "Glider Landing",                      "Sicily, Jul 1943",        "Sgt. John Baker", "\xF0\x9F\xAA\x82",             "theater_airborne", MAP_FLAG_AIRBORNE,   NULL },
    { "e2l2",      "Operation Husky",          "Airfield at Caltagirone",             "Sicily, Jul 1943",        "Sgt. John Baker", "\xF0\x9F\xAA\x82",             "theater_airborne", MAP_FLAG_NONE,       NULL },
    { "e2l3",      "Operation Husky",          "Gela",                                "Sicily, Jul 1943",        "Sgt. John Baker", "\xF0\x9F\xAA\x82",             "theater_airborne", MAP_FLAG_NONE,       NULL },
    { "e3l1",      "Italian Campaign",         "Monte Cassino I",                     "Italy, 1944",             "Sgt. John Baker", "\xF0\x9F\x8F\x9B\xEF\xB8\x8F", "theater_italy",    MAP_FLAG_NONE,       NULL },
    { "e3l2",      "Italian Campaign",         "Monte Cassino II",                    "Italy, 1944",             "Sgt. John Baker", "\xF0\x9F\x8F\x9B\xEF\xB8\x8F", "theater_italy",    MAP_FLAG_NONE,       NULL },
    { "e3l3",      "Italian Campaign",         "Anzio",                               "Italy, 1944",             "Sgt. John Baker", "\xF0\x9F\x8F\x9B\xEF\xB8\x8F", "theater_italy",    MAP_FLAG_NONE,       NULL },
    { "e3l4",      "Italian Campaign",         "Monte Battaglia",                     "Italy, 1944",             "Sgt. John Baker", "\xF0\x9F\x8F\x9B\xEF\xB8\x8F", "theater_italy",    MAP_FLAG_NONE,       NULL },

    /* Multiplayer — Allied Assault */
    { "mohdm1",    "Multiplayer",              "Southern France",                     "France",                  NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm2",    "Multiplayer",              "Destroyed Village",                   "France",                  NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm3",    "Multiplayer",              "Remagen",                             "Germany",                 NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm4",    "Multiplayer",              "The Crossroads",                      "France",                  NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm5",    "Multiplayer",              "Snowy Park",                          "Ardennes",                NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm6",    "Multiplayer",              "Stalingrad",                          "USSR",                    NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "mohdm7",    "Multiplayer",              "Algiers",                             "North Africa",            NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohaa",            MAP_FLAG_MP,         NULL },
    { "obj_team1", "Multiplayer",              "The Hunt",                            "France",                  NULL,              "\xF0\x9F\x8E\xAF",             "mohaa",            MAP_FLAG_MP,         NULL },
    { "obj_team2", "Multiplayer",              "V2 Rocket Facility",                  "Germany",                 NULL,              "\xF0\x9F\x8E\xAF",             "mohaa",            MAP_FLAG_MP,         NULL },
    { "obj_team3", "Multiplayer",              "Omaha Beach",                         "Normandy",                NULL,              "\xF0\x9F\x8E\xAF",             "mohaa",            MAP_FLAG_MP,         NULL },
    { "obj_team4", "Multiplayer",              "The Bridge",                          "France",                  NULL,              "\xF0\x9F\x8E\xAF",             "mohaa",            MAP_FLAG_MP,         NULL },

    /* Multiplayer — Spearhead */
    { "mp_bahnhof_dm",       "Multiplayer",    "Bahnhof",                             "Germany",                 NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_bazaar_dm",        "Multiplayer",    "Bazaar",                              "North Africa",            NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_brest_dm",         "Multiplayer",    "Brest",                               "France",                  NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_gewitter_dm",      "Multiplayer",    "Gewitter",                            "Germany",                 NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_holland_dm",       "Multiplayer",    "Holland",                             "Netherlands",             NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_malta_dm",         "Multiplayer",    "Malta",                               "Mediterranean",           NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_stadt_dm",         "Multiplayer",    "Stadt",                               "Germany",                 NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_unterseite_dm",    "Multiplayer",    "Unterseite",                          "Germany",                 NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_verschneit_dm",    "Multiplayer",    "Verschneit",                          "Ardennes",                NULL,              "\xE2\x9A\x94\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_ardennes_tow",     "Multiplayer",    "Ardennes",                            "Ardennes",                NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_berlin_tow",       "Multiplayer",    "Berlin",                              "Berlin",                  NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_druckkammern_tow", "Multiplayer",    "Druckkammern",                        "Germany",                 NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },
    { "mp_flughafen_tow",    "Multiplayer",    "Flughafen",                           "Germany",                 NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohsh",            MAP_FLAG_MP,         NULL },

    /* Multiplayer — Breakthrough */
    { "mp_bizertefort_obj",     "Multiplayer", "Bizerte Festung",                     "Tunisia",                 NULL,              "\xF0\x9F\x8E\xAF",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_bologna_obj",         "Multiplayer", "Bologna",                             "Italy",                   NULL,              "\xF0\x9F\x8E\xAF",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_castello_obj",        "Multiplayer", "Castello",                            "Italy",                   NULL,              "\xF0\x9F\x8E\xAF",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_palermo_obj",         "Multiplayer", "Palermo",                             "Sicily",                  NULL,              "\xF0\x9F\x8E\xAF",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_kasserline_tow",      "Multiplayer", "Kasserine",                           "Tunisia",                 NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_montebattaglia_tow",  "Multiplayer", "Monte Battaglia",                     "Italy",                   NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_montecassino_tow",    "Multiplayer", "Monte Cassino",                       "Italy",                   NULL,              "\xE2\x9B\x93\xEF\xB8\x8F",     "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_anzio_lib",           "Multiplayer", "Anzio",                               "Italy",                   NULL,              "\xF0\x9F\x94\x93",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_bizerteharbor_lib",   "Multiplayer", "Bizerte Harbor",                      "Tunisia",                 NULL,              "\xF0\x9F\x94\x93",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_ship_lib",            "Multiplayer", "Stuckguter",                          "Mediterranean",           NULL,              "\xF0\x9F\x94\x93",             "mohbt",            MAP_FLAG_MP,         NULL },
    { "mp_tunisia_lib",         "Multiplayer", "Tunisia",                             "Tunisia",                 NULL,              "\xF0\x9F\x94\x93",             "mohbt",            MAP_FLAG_MP,         NULL },
};

static inline const sofiaMohaaMapEntry_t *SofiaDiscord_LookupMap( const char *mapname ) {
    char   norm[64];
    size_t i;
    SofiaDiscord_NormalizeMapName( mapname, norm, sizeof( norm ) );
    if ( !norm[0] ) return NULL;
    for ( i = 0; i < sizeof( s_sofiaMohaaMapTable ) / sizeof( s_sofiaMohaaMapTable[0] ); i++ ) {
        if ( SofiaDiscord_StrCaseCmp( norm, s_sofiaMohaaMapTable[i].map ) == 0 ) {
            return &s_sofiaMohaaMapTable[i];
        }
    }
    return NULL;
}

/* --------------------------------------------------------------------------
 * Weapon & Equipment Lookup Table
 * -------------------------------------------------------------------------- */

static const sofiaMohaaWeaponEntry_t s_sofiaMohaaWeaponTable[] = {
    /* Pistols & Revolvers */
    { "colt45",              "Colt M1911A1",              "U.S. Pistol, Automatic, Cal. .45, M1911A1",         "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "silencedpistol",      "High Standard HDM",         "High Standard Model HD Military (OSS)",             "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 1, 0 },
    { "p38",                 "Walther Pistole 38 (P38)",  "Pistole 38 (Walther P38)",                          "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "webley_revolver",     "Webley Mk VI",              "Pistol, Revolver, Webley, No. 1 Mk VI",             "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "nagant_revolver",     "Nagant M1895",              "7.62mm Revolver Model 1895 (Nagant)",               "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "it_w_beretta",        "Beretta M1934",             "Pistola Beretta Modello 1934",                      "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "beretta",             "Beretta M1934",             "Pistola Beretta Modello 1934",                      "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },

    /* Submachine Guns & Suppressed Carbine */
    { "thompsonsmg",         "Thompson M1A1 Submachine Gun", "U.S. Submachine Gun, Cal. .45, M1A1",            "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "mp40",                "Maschinenpistole 40 (MP 40)", "Maschinenpistole 40",                             "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "sten",                "Sten Mark II",              "Machine Carbine, 9mm, Sten Mk II",                  "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "ppsh_smg",            "Pistolet-Pulemyot Shpagina (PPSh-41)", "Pistolet-Pulemyot Shpagina 1941",        "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "it_w_moschetto",      "Beretta MAB 38A",           "Moschetto Automatico Beretta Modello 38A",          "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "delisle",             "De Lisle Carbine",          "De Lisle Commando Carbine (.45 ACP)",               NULL,               "wpn_rifle",   0, 0, 0 },

    /* Rifles & Sniper Rifles */
    { "m1_garand",           "M1 Garand",                 "U.S. Rifle, Caliber .30, M1",                       NULL,               "wpn_rifle",   0, 0, 0 },
    { "springfield",         "M1903A4 Springfield",       "U.S. Rifle, Caliber .30, M1903A4",                  "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "kar98",               "Karabiner 98k",             "Mauser Karabiner 98 kurz",                          NULL,               "wpn_rifle",   0, 0, 0 },
    { "kar98sniper",         "Karabiner 98k (Zf.39)",     "Mauser Karabiner 98 kurz (Zielfernrohr 39)",        "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "g43",                 "Gewehr 43 (Zf.4)",          "Gewehr 43 (Zielfernrohr 4)",                        NULL,               "wpn_rifle",   0, 0, 0 },
    { "enfield",             "Lee-Enfield No. 4 Mk I",    "Rifle, No. 4, Mk I (Lee-Enfield)",                  NULL,               "wpn_rifle",   0, 0, 0 },
    { "uk_w_l42a1",          "Lee-Enfield No. 4 (T)",     "Rifle, No. 4, Mk I (T) (Lee-Enfield)",              "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "mosin_nagant_rifle",  "Mosin-Nagant M91/30",       "7.62mm Mosin-Nagant Model 1891/30",                 NULL,               "wpn_rifle",   0, 0, 0 },
    { "svt_rifle",           "Tokarev SVT-40 (PU)",       "Samozaryadnaya Vintovka Tokareva 1940 (PU)",        "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "it_w_carcano",        "Carcano M1891",             "Fucile Modello 1891 (Carcano)",                     NULL,               "wpn_rifle",   0, 0, 0 },
    { "carcano",             "Carcano M1891",             "Fucile Modello 1891 (Carcano)",                     NULL,               "wpn_rifle",   0, 0, 0 },

    /* Automatic Rifles, Shotgun, MGs & Anti-Tank */
    { "bar",                 "Browning Automatic Rifle (M1918A2)", "U.S. Automatic Rifle, Cal. .30, M1918A2",  NULL,               "wpn_rifle",   0, 0, 0 },
    { "mp44",                "Sturmgewehr 44 (StG 44)",   "Sturmgewehr 44 (MP 44)",                            NULL,               "wpn_rifle",   0, 0, 0 },
    { "fg42",                "Fallschirmjaegergewehr 42 (FG 42)", "Fallschirmj\xC3\xA4gergewehr 42",            NULL,               "wpn_rifle",   0, 0, 0 },
    { "shotgun",             "Winchester Model 1912 Trench Gun", "Winchester Model 1912 Trench Gun",            NULL,               "wpn_rifle",   0, 0, 0 },
    { "uk_w_vickers",        "Vickers-Berthier Mk III",   "Vickers-Berthier Light Machine Gun Mk III",         NULL,               "wpn_rifle",   0, 0, 0 },
    { "it_w_breda",          "Breda Modello 30",          "Fucile Mitragliatore Breda Modello 30",             NULL,               "wpn_rifle",   0, 0, 0 },
    { "mg42carryable",       "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42",                               "\xF0\x9F\x94\xAB", "wpn_turret",  0, 0, 0 },
    { "bazooka",             "M1A1 Bazooka",              "Rocket Launcher, 2.36-inch, M1A1",                  "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },
    { "panzerschreck",       "RPzB 54 Panzerschreck",     "Raketenpanzerb\xC3\xBC""chse 54 \"Panzerschreck\"", "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },
    { "uk_w_piat",           "Projector, Infantry, Anti Tank (PIAT)", "Projector, Infantry, Anti Tank",        "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },

    /* Grenades & Smoke */
    { "m2frag_grenade",      "Mk 2 Frag Grenade",         "Grenade, Hand, Fragmentation, Mk 2",                "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "steilhandgranate",    "Stielhandgranate 24",       "Stielhandgranate Modell 24",                        "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "mills_grenade",       "No. 36M Mills Bomb",        "Grenade, Hand, No. 36M Mk I",                       "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "russian_f1_grenade",  "F-1 Frag Grenade",          "F-1 Hand Fragmentation Grenade",                    "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "it_w_bombamano",      "SRCM Mod. 35",              "Bomba a Mano SRCM Modello 35",                      "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "it_w_bomba",          "SRCM Mod. 35",              "Bomba a Mano SRCM Modello 35",                      "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "bomba_a_mano",        "SRCM Mod. 35",              "Bomba a Mano SRCM Modello 35",                      "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "m18_smoke_grenade",   "M18 Smoke Grenade",         "Grenade, Hand, Smoke, M18",                         "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "nebelhandgranate",    "Nebelhandgranate 39",       "Nebelhandgranate 39 (Nebelkerze 39)",               "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "rdg-1_smoke_grenade", "RDG-1 Smoke Grenade",       "Ruchnaya Dymovaya Granata RDG-1",                   "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "it_w_bombabreda",     "Breda Mod. 35",             "Bomba a Mano Breda Modello 35",                     "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },

    /* Emplaced Weapons, Artillery & Field Gear */
    { "mg42",                "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42 (Mounted)",                     "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "mg42_mounted",        "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42 (Mounted)",                     "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "30cal",               "M1919A4 Browning",          "Browning Machine Gun, Cal. .30, M1919A4",           "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "m1919",               "M1919A4 Browning",          "Browning Machine Gun, Cal. .30, M1919A4",           "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "breda38",             "Breda Mod. 38",             "Mitragliatrice Breda Modello 38",                   "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "it_w_breda38",        "Breda Mod. 38",             "Mitragliatrice Breda Modello 38",                   "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "dtm",                 "DTM",                       "7.62mm Degtyaryov Tank Machine Gun (DTM)",          "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "t34_dtm",             "DTM",                       "7.62mm Degtyaryov Tank Machine Gun (DTM)",          "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "tank_dtm",            "DTM",                       "7.62mm Degtyaryov Tank Machine Gun (DTM)",          "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "spzb41",              "2.8 cm sPzB 41",            "2.8 cm schwere Panzerb\xC3\xBC""chse 41",             "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "halftrack_at",        "2.8 cm sPzB 41",            "2.8 cm schwere Panzerb\xC3\xBC""chse 41",             "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "flak88",              "8.8 cm FlaK 36",            "8.8 cm Flugabwehrkanone 36",                        "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "flakvierling",        "Flakvierling 38",           "2 cm Flakvierling 38",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "p_aagun_cannon",      "Flakvierling 38",           "2 cm Flakvierling 38",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },

    /* In-game CS_WEAPONS display-name aliases */
    { "colt 45",                "Colt M1911A1",            "U.S. Pistol, Automatic, Cal. .45, M1911A1",         "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "hi-standard silenced",   "High Standard HDM",       "High Standard Model HD Military (OSS)",             "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 1, 0 },
    { "walther p38",            "Walther Pistole 38 (P38)", "Pistole 38 (Walther P38)",                         "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "webley revolver",        "Webley Mk VI",            "Pistol, Revolver, Webley, No. 1 Mk VI",             "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "nagant revolver",        "Nagant M1895",            "7.62mm Revolver Model 1895 (Nagant)",               "\xF0\x9F\x94\xAB", "wpn_pistol",  0, 0, 0 },
    { "thompson",               "Thompson M1A1 Submachine Gun", "U.S. Submachine Gun, Cal. .45, M1A1",         "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "mp40",                   "Maschinenpistole 40 (MP 40)", "Maschinenpistole 40",                           "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "sten",                   "Sten Mark II",            "Machine Carbine, 9mm, Sten Mk II",                  "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "ppsh",                   "Pistolet-Pulemyot Shpagina (PPSh-41)", "Pistolet-Pulemyot Shpagina 1941",      "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "moschetto",              "Beretta MAB 38A",         "Moschetto Automatico Beretta Modello 38A",          "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "delisle carbine",        "De Lisle Carbine",        "De Lisle Commando Carbine (.45 ACP)",               NULL,               "wpn_rifle",   0, 0, 0 },
    { "m1 garand",              "M1 Garand",               "U.S. Rifle, Caliber .30, M1",                       NULL,               "wpn_rifle",   0, 0, 0 },
    { "springfield '03 sniper", "M1903A4 Springfield",     "U.S. Rifle, Caliber .30, M1903A4",                  "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "mauser kar 98k",         "Karabiner 98k",           "Mauser Karabiner 98 kurz",                          NULL,               "wpn_rifle",   0, 0, 0 },
    { "kar98 - sniper",         "Karabiner 98k (Zf.39)",   "Mauser Karabiner 98 kurz (Zielfernrohr 39)",        "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "gewehr 43",              "Gewehr 43 (Zf.4)",        "Gewehr 43 (Zielfernrohr 4)",                        NULL,               "wpn_rifle",   0, 0, 0 },
    { "lee-enfield",            "Lee-Enfield No. 4 Mk I",  "Rifle, No. 4, Mk I (Lee-Enfield)",                  NULL,               "wpn_rifle",   0, 0, 0 },
    { "enfield l42a1",          "Lee-Enfield No. 4 (T)",   "Rifle, No. 4, Mk I (T) (Lee-Enfield)",              "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "mosin nagant",           "Mosin-Nagant M91/30",     "7.62mm Mosin-Nagant Model 1891/30",                 NULL,               "wpn_rifle",   0, 0, 0 },
    { "svt 40",                 "Tokarev SVT-40 (PU)",     "Samozaryadnaya Vintovka Tokareva 1940 (PU)",        "\xF0\x9F\x8E\xAF", "wpn_sniper",  0, 0, 0 },
    { "bar",                    "Browning Automatic Rifle (M1918A2)", "U.S. Automatic Rifle, Cal. .30, M1918A2", NULL,              "wpn_rifle",   0, 0, 0 },
    { "mp44",                   "Sturmgewehr 44 (StG 44)", "Sturmgewehr 44 (MP 44)",                            NULL,               "wpn_rifle",   0, 0, 0 },
    { "shotgun",                "Winchester Model 1912 Trench Gun", "Winchester Model 1912 Trench Gun",         NULL,               "wpn_rifle",   0, 0, 0 },
    { "vickers-berthier",       "Vickers-Berthier Mk III", "Vickers-Berthier Light Machine Gun Mk III",         NULL,               "wpn_rifle",   0, 0, 0 },
    { "breda",                  "Breda Modello 30",        "Fucile Mitragliatore Breda Modello 30",             NULL,               "wpn_rifle",   0, 0, 0 },
    { "mg42",                   "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42",                             "\xF0\x9F\x94\xAB", "wpn_turret",  0, 0, 0 },
    { "bazooka",                "M1A1 Bazooka",            "Rocket Launcher, 2.36-inch, M1A1",                  "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },
    { "panzerschreck",          "RPzB 54 Panzerschreck",   "Raketenpanzerb\xC3\xBC""chse 54 \"Panzerschreck\"", "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },
    { "piat",                   "Projector, Infantry, Anti Tank (PIAT)", "Projector, Infantry, Anti Tank",      "\xF0\x9F\x92\xA5", "wpn_heavy",   0, 0, 0 },
    { "frag grenade",           "Mk 2 Frag Grenade",       "Grenade, Hand, Fragmentation, Mk 2",                "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "stielhandgranate",       "Stielhandgranate 24",     "Stielhandgranate Modell 24",                        "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "mills grenade",          "No. 36M Mills Bomb",      "Grenade, Hand, No. 36M Mk I",                       "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "f1 grenade",             "F-1 Frag Grenade",        "F-1 Hand Fragmentation Grenade",                    "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "smoke grenade",          "M18 Smoke Grenade",       "Grenade, Hand, Smoke, M18",                         "\xF0\x9F\x92\xA5", "wpn_grenade", 0, 0, 0 },
    { "flak38",              "Flakvierling 38",           "2 cm Flakvierling 38",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "nebelwerfer",         "Nebelwerfer 41",            "15 cm Nebelwerfer 41",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "mortar",              "Granatwerfer 34",           "8 cm Granatwerfer 34",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "granatwerfer",        "Granatwerfer 34",           "8 cm Granatwerfer 34",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "cannone47",           "Cannone 47/32",             "Cannone da 47/32 Modello 1935",                     "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "it_w_cannone47",      "Cannone 47/32",             "Cannone da 47/32 Modello 1935",                     "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "minedetector",        "Sweeping Mines (SCR-625)",  "Detector Set SCR-625",                              "\xF0\x9F\xA7\xB2", "wpn_tool",    0, 0, 1 },
    { "mine_detector",       "Sweeping Mines (SCR-625)",  "Detector Set SCR-625",                              "\xF0\x9F\xA7\xB2", "wpn_tool",    0, 0, 1 },
    { "binoculars",          "Binoculars",                "M3 6\xC3\x97""30 Field Binoculars",                  "\xF0\x9F\x94\xAD", "wpn_tool",    0, 0, 0 },
    { "papers",              "ID Papers",                 "Forged Wehrmacht Identification Papers",            "\xF0\x9F\x93\x84", "wpn_tool",    0, 1, 0 },
    { "id_papers",           "ID Papers",                 "Forged Wehrmacht Identification Papers",            "\xF0\x9F\x93\x84", "wpn_tool",    0, 1, 0 },
    { "mp 40",               "Maschinenpistole 40 (MP 40)", "Maschinenpistole 40",                             "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "mp 44",               "Sturmgewehr 44 (StG 44)",   "Sturmgewehr 44 (MP 44)",                            NULL,               "wpn_rifle",   0, 0, 0 },
    { "stg44",               "Sturmgewehr 44 (StG 44)",   "Sturmgewehr 44 (MP 44)",                            NULL,               "wpn_rifle",   0, 0, 0 },
    { "stg 44",              "Sturmgewehr 44 (StG 44)",   "Sturmgewehr 44 (MP 44)",                            NULL,               "wpn_rifle",   0, 0, 0 },
    { "fg 42",               "Fallschirmjaegergewehr 42 (FG 42)", "Fallschirmj\xC3\xA4gergewehr 42",            NULL,               "wpn_rifle",   0, 0, 0 },
    { "g 43",                "Gewehr 43 (Zf.4)",          "Gewehr 43 (Zielfernrohr 4)",                        NULL,               "wpn_rifle",   0, 0, 0 },
    { "sten mark ii",        "Sten Mark II",              "Machine Carbine, 9mm, Sten Mk II",                  "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "ppsh smg",            "Pistolet-Pulemyot Shpagina (PPSh-41)", "Pistolet-Pulemyot Shpagina 1941",       "\xF0\x9F\x94\xAB", "wpn_smg",     0, 0, 0 },
    { "mosin nagant rifle",  "Mosin-Nagant M91/30",       "7.62mm Mosin-Nagant Model 1891/30",                 NULL,               "wpn_rifle",   0, 0, 0 },
    { "portable mg42",       "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42",                               "\xF0\x9F\x94\xAB", "wpn_turret",  0, 0, 0 },
    { "packed mg42 turret",  "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42",                               "\xF0\x9F\x94\xAB", "wpn_turret",  0, 0, 0 },
    { "sdkfzmg42",           "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42 (Mounted)",                     "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "jeep .30 cal",        "M1919A4 Browning",          "Browning Machine Gun, Cal. .30, M1919A4",           "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { ".30 cal",             "M1919A4 Browning",          "Browning Machine Gun, Cal. .30, M1919A4",           "\xF0\x9F\x94\xAB", "wpn_turret",  1, 0, 0 },
    { "pzb41 anti-tank",     "2.8 cm sPzB 41",            "2.8 cm schwere Panzerb\xC3\xBC""chse 41",          "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "flak 88",             "8.8 cm FlaK 36",            "8.8 cm Flugabwehrkanone 36",                        "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
    { "aa gun (flakvierling 38)", "Flakvierling 38",      "2 cm Flakvierling 38",                              "\xF0\x9F\x92\xA5", "wpn_heavy",   1, 0, 0 },
};

static inline void SofiaDiscord_NormalizeWeaponStem( const char *raw, char *out, size_t outSize ) {
    const char *base = raw;
    size_t      len;
    size_t      i;
    if ( !out || outSize == 0 ) return;
    if ( !raw || !raw[0] ) {
        out[0] = '\0';
        return;
    }
    for ( i = 0; raw[i]; i++ ) {
        if ( raw[i] == '/' || raw[i] == '\\' ) {
            base = raw + i + 1;
        }
    }
    len = strlen( base );
    if ( len > 4 && SofiaDiscord_StrCaseCmp( base + len - 4, ".tik" ) == 0 ) {
        len -= 4;
    }
    if ( len >= outSize ) len = outSize - 1;
    for ( i = 0; i < len; i++ ) {
        out[i] = (char)tolower( (unsigned char)base[i] );
    }
    out[len] = '\0';
}

static inline const sofiaMohaaWeaponEntry_t *SofiaDiscord_LookupWeapon(
    const char *raw, int historicalNo4T, char *shortOut, size_t shortSize, char *fullOut, size_t fullSize ) {
    char   stem[64];
    size_t i;
    SofiaDiscord_NormalizeWeaponStem( raw, stem, sizeof( stem ) );
    if ( !stem[0] ) {
        if ( shortOut && shortSize ) shortOut[0] = '\0';
        if ( fullOut && fullSize ) fullOut[0] = '\0';
        return NULL;
    }
    for ( i = 0; i < sizeof( s_sofiaMohaaWeaponTable ) / sizeof( s_sofiaMohaaWeaponTable[0] ); i++ ) {
        if ( SofiaDiscord_StrCaseCmp( stem, s_sofiaMohaaWeaponTable[i].stem ) == 0 ) {
            (void)historicalNo4T;
            if ( shortOut && shortSize ) SofiaDiscord_CopyStr( shortOut, shortSize, s_sofiaMohaaWeaponTable[i].short_official );
            if ( fullOut && fullSize ) SofiaDiscord_CopyStr( fullOut, fullSize, s_sofiaMohaaWeaponTable[i].full_official );
            return &s_sofiaMohaaWeaponTable[i];
        }
    }
    if ( shortOut && shortSize ) {
        SofiaDiscord_PrettifyStem( stem, shortOut, shortSize );
    }
    if ( fullOut && fullSize ) {
        SofiaDiscord_PrettifyStem( stem, fullOut, fullSize );
    }
    return NULL;
}

/* --------------------------------------------------------------------------
 * Game / Difficulty / Gametype Helpers
 * -------------------------------------------------------------------------- */

static inline const char *SofiaDiscord_FormatGameTitle( int targetGame ) {
    switch ( targetGame ) {
    case 1:  return "MOHAA: Spearhead";
    case 2:  return "MOHAA: Breakthrough";
    default: return "MOHAA: Allied Assault";
    }
}

static inline const char *SofiaDiscord_ExpansionAssetKey( int targetGame ) {
    switch ( targetGame ) {
    case 1:  return "mohsh";
    case 2:  return "mohbt";
    default: return "mohaa";
    }
}

static inline const char *SofiaDiscord_FormatDifficulty( int skill ) {
    switch ( skill ) {
    case 0:  return "Easy";
    case 2:  return "Hard";
    default: return "Medium";
    }
}

static inline void SofiaDiscord_GametypeInfo( int gametype, const char **label, const char **emoji ) {
    switch ( gametype ) {
    case 1:  *label = "Free-For-All"; *emoji = "\xE2\x9A\x94\xEF\xB8\x8F"; break; /* ⚔️ */
    case 2:  *label = "Team Match";   *emoji = "\xE2\x9A\x94\xEF\xB8\x8F"; break; /* ⚔️ */
    case 3:  *label = "Round-Based";  *emoji = "\xE2\x9A\x94\xEF\xB8\x8F"; break; /* ⚔️ */
    case 4:  *label = "Objective";    *emoji = "\xF0\x9F\x8E\xAF";         break; /* 🎯 */
    case 5:  *label = "Tug of War";   *emoji = "\xE2\x9B\x93\xEF\xB8\x8F"; break; /* ⛓️ */
    case 6:  *label = "Liberation";   *emoji = "\xF0\x9F\x94\x93";         break; /* 🔓 */
    default: *label = "Multiplayer";  *emoji = "\xE2\x9A\x94\xEF\xB8\x8F"; break;
    }
}

static inline const char *SofiaDiscord_TeamLabel( int team, int gametype ) {
    if ( gametype == 1 ) return "Free";
    switch ( team ) {
    case 1:  return "Spectator";
    case 2:  return "Free";
    case 3:  return "Allies";
    case 4:  return "Axis";
    default: return "Allies";
    }
}

/* --------------------------------------------------------------------------
 * Presence Formatter & JSON Payload Builder
 * -------------------------------------------------------------------------- */

static inline void SofiaDiscord_AppendEmojiPrefix( char *buf, size_t bufSize, int useEmojis, const char *emoji, const char *text ) {
    if ( useEmojis && emoji && emoji[0] ) {
        snprintf( buf, bufSize, "%s %s", emoji, text ? text : "" );
    } else {
        SofiaDiscord_CopyStr( buf, bufSize, text ? text : "" );
    }
}

static inline void SofiaDiscord_FormatPresence( const sofiaDiscordSnapshot_t *snap, sofiaDiscordPresence_t *out ) {
    const char *gameTitle;
    const char *expAsset;
    const sofiaMohaaMapEntry_t *mapInfo;
    char        cleanWorld[128];
    char        cleanHost[128];
    char        prettyMap[64];
    char        shortWeapon[64];
    char        fullWeapon[128];
    const sofiaMohaaWeaponEntry_t *wpnInfo;
    int         hp;

    if ( !snap || !out ) return;
    memset( out, 0, sizeof( *out ) );

    gameTitle = SofiaDiscord_FormatGameTitle( snap->target_game );
    expAsset  = SofiaDiscord_ExpansionAssetKey( snap->target_game );
    mapInfo   = SofiaDiscord_LookupMap( snap->mapname );

    SofiaDiscord_SanitizeString( snap->world_message, cleanWorld, sizeof( cleanWorld ) );
    SofiaDiscord_SanitizeString( snap->hostname, cleanHost, sizeof( cleanHost ) );

    if ( mapInfo ) {
        SofiaDiscord_CopyStr( prettyMap, sizeof( prettyMap ), mapInfo->level_name );
    } else if ( cleanWorld[0] ) {
        SofiaDiscord_CopyStr( prettyMap, sizeof( prettyMap ), cleanWorld );
    } else {
        char norm[64];
        SofiaDiscord_NormalizeMapName( snap->mapname, norm, sizeof( norm ) );
        if ( norm[0] ) {
            SofiaDiscord_PrettifyStem( norm, prettyMap, sizeof( prettyMap ) );
        } else {
            SofiaDiscord_CopyStr( prettyMap, sizeof( prettyMap ), "Unknown Map" );
        }
    }

    /* 1. Main Menu */
    if ( snap->conn_state == 0 ) {
        SofiaDiscord_AppendEmojiPrefix( out->details, sizeof( out->details ), snap->use_emojis, "\xF0\x9F\x8E\x96\xEF\xB8\x8F", "Main Menu" );
        snprintf( out->state, sizeof( out->state ), "%s \xC2\xB7 Sofia Edition", gameTitle );
        SofiaDiscord_CopyStr( out->large_image, sizeof( out->large_image ), expAsset );
        SofiaDiscord_CopyStr( out->large_text, sizeof( out->large_text ), gameTitle );
        goto truncate_all;
    }

    /* 2. Loading / Briefing */
    if ( snap->conn_state == 1 || ( mapInfo && ( mapInfo->flags & MAP_FLAG_BRIEFING ) ) ) {
        if ( mapInfo && ( mapInfo->flags & MAP_FLAG_BRIEFING ) ) {
            char tmp[128];
            snprintf( tmp, sizeof( tmp ), "Briefing: %s", mapInfo->mission_group );
            SofiaDiscord_AppendEmojiPrefix( out->details, sizeof( out->details ), snap->use_emojis, "\xF0\x9F\x8E\x96\xEF\xB8\x8F", tmp );
            SofiaDiscord_CopyStr( out->state, sizeof( out->state ), mapInfo->location_year );
            SofiaDiscord_CopyStr( out->large_image, sizeof( out->large_image ), mapInfo->theater_asset_key );
            SofiaDiscord_CopyStr( out->large_text, sizeof( out->large_text ), gameTitle );
        } else {
            char tmp[128];
            const char *em = mapInfo ? mapInfo->theater_emoji : "\xF0\x9F\x8E\x96\xEF\xB8\x8F";
            snprintf( tmp, sizeof( tmp ), "Loading: %s", prettyMap );
            SofiaDiscord_AppendEmojiPrefix( out->details, sizeof( out->details ), snap->use_emojis, em, tmp );
            SofiaDiscord_CopyStr( out->state, sizeof( out->state ), mapInfo ? mapInfo->location_year : gameTitle );
            SofiaDiscord_CopyStr( out->large_image, sizeof( out->large_image ), mapInfo ? mapInfo->theater_asset_key : expAsset );
            SofiaDiscord_CopyStr( out->large_text, sizeof( out->large_text ), gameTitle );
        }
        goto truncate_all;
    }

    wpnInfo = SofiaDiscord_LookupWeapon(
        snap->weapon_raw, snap->historical_no4t, shortWeapon, sizeof( shortWeapon ), fullWeapon, sizeof( fullWeapon ) );
    hp      = snap->health < 0 ? 0 : snap->health;

    /* 3. Single Player Active */
    if ( snap->gametype == 0 ) {
        const char *diff = SofiaDiscord_FormatDifficulty( snap->skill );
        const char *em   = mapInfo ? mapInfo->theater_emoji : "\xF0\x9F\xAA\x96";
        const char *grp  = mapInfo ? mapInfo->mission_group : gameTitle;
        char        detBuf[128];
        char        roleBuf[96];

        snprintf( detBuf, sizeof( detBuf ), "%s \xE2\x80\x94 %s", prettyMap, grp );
        SofiaDiscord_AppendEmojiPrefix( out->details, sizeof( out->details ), snap->use_emojis, em, detBuf );

        SofiaDiscord_CopyStr( out->large_image, sizeof( out->large_image ), mapInfo ? mapInfo->theater_asset_key : expAsset );
        if ( mapInfo && mapInfo->protagonist ) {
            snprintf( out->large_text, sizeof( out->large_text ), "%s \xC2\xB7 %s (%s)", gameTitle, mapInfo->location_year, mapInfo->protagonist );
        } else {
            SofiaDiscord_CopyStr( out->large_text, sizeof( out->large_text ), gameTitle );
        }

        if ( snap->is_dead || hp <= 0 ) {
            if ( snap->use_emojis ) {
                snprintf( out->state, sizeof( out->state ), "\xF0\x9F\x92\x80 KIA \xC2\xB7 %s", diff );
            } else {
                snprintf( out->state, sizeof( out->state ), "KIA \xC2\xB7 %s", diff );
            }
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), "wpn_tool" );
            snprintf( out->small_text, sizeof( out->small_text ), "KIA \xC2\xB7 %s", diff );
            goto truncate_all;
        }

        /* Priority: Tank/Vehicle -> Turret -> Undercover -> Mine Detector -> Infantry */
        roleBuf[0] = '\0';
        if ( ( snap->is_vehicle || snap->vehicle_health > 0 ) && mapInfo && ( mapInfo->flags & MAP_FLAG_TANK ) ) {
            const char *vname = mapInfo->vehicle_label ? mapInfo->vehicle_label : "Tank";
            char tmp[80];
            snprintf( tmp, sizeof( tmp ), "Driving %s", vname );
            SofiaDiscord_AppendEmojiPrefix( roleBuf, sizeof( roleBuf ), snap->use_emojis, "\xF0\x9F\x9B\xA1\xEF\xB8\x8F", tmp );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), "wpn_heavy" );
        } else if ( ( snap->is_vehicle || snap->vehicle_health > 0 ) && mapInfo && ( mapInfo->flags & MAP_FLAG_VEHICLE ) ) {
            const char *vname = mapInfo->vehicle_label ? mapInfo->vehicle_label : "Vehicle";
            SofiaDiscord_AppendEmojiPrefix( roleBuf, sizeof( roleBuf ), snap->use_emojis, "\xF0\x9F\x9A\x99", vname );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), "wpn_tool" );
        } else if ( snap->is_turret || ( wpnInfo && wpnInfo->is_turret ) ) {
            const char *tname = shortWeapon[0] ? shortWeapon : "Turret";
            const char *tem   = ( wpnInfo && wpnInfo->emoji ) ? wpnInfo->emoji : "\xF0\x9F\x94\xAB";
            char tmp[80];
            snprintf( tmp, sizeof( tmp ), "Manning %s", tname );
            SofiaDiscord_AppendEmojiPrefix( roleBuf, sizeof( roleBuf ), snap->use_emojis, tem, tmp );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), wpnInfo ? wpnInfo->asset_key : "wpn_turret" );
        } else if ( ( mapInfo && ( mapInfo->flags & MAP_FLAG_UNDERCOVER ) ) && wpnInfo && wpnInfo->is_undercover_item ) {
            char tmp[80];
            snprintf( tmp, sizeof( tmp ), "Undercover \xC2\xB7 %s", shortWeapon );
            SofiaDiscord_AppendEmojiPrefix( roleBuf, sizeof( roleBuf ), snap->use_emojis, "\xF0\x9F\x95\xB5\xEF\xB8\x8F", tmp );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), wpnInfo->asset_key );
        } else if ( wpnInfo && wpnInfo->is_mine_detector ) {
            SofiaDiscord_AppendEmojiPrefix( roleBuf, sizeof( roleBuf ), snap->use_emojis, "\xF0\x9F\xA7\xB2", shortWeapon );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), "wpn_tool" );
        } else if ( shortWeapon[0] ) {
            SofiaDiscord_CopyStr( roleBuf, sizeof( roleBuf ), shortWeapon );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), wpnInfo ? wpnInfo->asset_key : "wpn_rifle" );
        }

        {
            char hpStr[32];
            char killsStr[32];
            char coreState[128];
            if ( snap->use_emojis ) {
                snprintf( hpStr, sizeof( hpStr ), "\xE2\x9D\xA4\xEF\xB8\x8F %d%%", hp );
            } else {
                snprintf( hpStr, sizeof( hpStr ), "%d%% HP", hp );
            }
            if ( snap->kills > 0 ) {
                if ( snap->use_emojis ) {
                    snprintf( killsStr, sizeof( killsStr ), " \xC2\xB7 \xF0\x9F\x92\x80 %d", snap->kills );
                } else {
                    snprintf( killsStr, sizeof( killsStr ), " \xC2\xB7 %d Kills", snap->kills );
                }
            } else {
                killsStr[0] = '\0';
            }
            if ( roleBuf[0] ) {
                snprintf( coreState, sizeof( coreState ), "%s \xC2\xB7 %s \xC2\xB7 %s%s", diff, hpStr, roleBuf, killsStr );
            } else {
                snprintf( coreState, sizeof( coreState ), "%s \xC2\xB7 %s%s", diff, hpStr, killsStr );
            }
            if ( snap->is_paused ) {
                char pausedPrefix[128];
                SofiaDiscord_AppendEmojiPrefix( pausedPrefix, sizeof( pausedPrefix ), snap->use_emojis, "\xE2\x8F\xB8\xEF\xB8\x8F", "Paused" );
                snprintf( out->state, sizeof( out->state ), "%s \xC2\xB7 %s", pausedPrefix, coreState );
            } else {
                SofiaDiscord_CopyStr( out->state, sizeof( out->state ), coreState );
            }
        }

        if ( fullWeapon[0] ) {
            snprintf( out->small_text, sizeof( out->small_text ), "%s \xC2\xB7 %s", fullWeapon, diff );
        } else {
            SofiaDiscord_CopyStr( out->small_text, sizeof( out->small_text ), diff );
        }
        goto truncate_all;
    }

    /* 4. Multiplayer Active */
    {
        const char *gtLabel = NULL;
        const char *gtEmoji = NULL;
        const char *teamLbl = SofiaDiscord_TeamLabel( snap->team, snap->gametype );
        char        detBuf[128];

        SofiaDiscord_GametypeInfo( snap->gametype, &gtLabel, &gtEmoji );
        snprintf( detBuf, sizeof( detBuf ), "%s: %s", gtLabel, prettyMap );
        SofiaDiscord_AppendEmojiPrefix( out->details, sizeof( out->details ), snap->use_emojis, gtEmoji, detBuf );

        SofiaDiscord_CopyStr( out->large_image, sizeof( out->large_image ), mapInfo ? mapInfo->theater_asset_key : expAsset );
        if ( snap->show_server && cleanHost[0] ) {
            snprintf( out->large_text, sizeof( out->large_text ), "%s \xC2\xB7 %s", gameTitle, cleanHost );
        } else {
            snprintf( out->large_text, sizeof( out->large_text ), "%s Multiplayer", gameTitle );
        }

        if ( snap->is_spectating || snap->team == 1 ) {
            SofiaDiscord_AppendEmojiPrefix( out->state, sizeof( out->state ), snap->use_emojis, "\xF0\x9F\x91\x81\xEF\xB8\x8F", "Spectating" );
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), "mp_spec" );
            snprintf( out->small_text, sizeof( out->small_text ), "Spectator \xC2\xB7 %s", gtLabel );
        } else if ( snap->is_dead || hp <= 0 ) {
            if ( snap->use_emojis ) {
                snprintf( out->state, sizeof( out->state ), "\xF0\x9F\x92\x80 KIA \xC2\xB7 %s", teamLbl );
            } else {
                snprintf( out->state, sizeof( out->state ), "KIA \xC2\xB7 %s", teamLbl );
            }
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), snap->team == 4 ? "mp_axis" : "mp_allies" );
            snprintf( out->small_text, sizeof( out->small_text ), "KIA \xC2\xB7 %s", gtLabel );
        } else {
            char hpStr[32];
            char killsStr[24];
            if ( snap->use_emojis ) {
                snprintf( hpStr, sizeof( hpStr ), "\xE2\x9D\xA4\xEF\xB8\x8F %d%%", hp );
            } else {
                snprintf( hpStr, sizeof( hpStr ), "%d%% HP", hp );
            }
            if ( snap->kills > 0 ) {
                snprintf( killsStr, sizeof( killsStr ), " \xC2\xB7 %dK", snap->kills );
            } else {
                killsStr[0] = '\0';
            }
            if ( shortWeapon[0] ) {
                snprintf( out->state, sizeof( out->state ), "%s \xC2\xB7 %s \xC2\xB7 %s%s", teamLbl, hpStr, shortWeapon, killsStr );
            } else {
                snprintf( out->state, sizeof( out->state ), "%s \xC2\xB7 %s%s", teamLbl, hpStr, killsStr );
            }
            SofiaDiscord_CopyStr( out->small_image, sizeof( out->small_image ), snap->team == 4 ? "mp_axis" : "mp_allies" );
            snprintf( out->small_text, sizeof( out->small_text ), "%s \xC2\xB7 %s", fullWeapon[0] ? fullWeapon : teamLbl, gtLabel );
        }

        if ( snap->max_clients > 1 && snap->player_count > 0 ) {
            out->party_size = snap->player_count;
            out->party_max  = snap->max_clients;
        }
    }

truncate_all:
    SofiaDiscord_TruncateUtf8( out->details, SOFIA_RPC_STR_MAX );
    SofiaDiscord_TruncateUtf8( out->state, SOFIA_RPC_STR_MAX );
    SofiaDiscord_TruncateUtf8( out->large_text, SOFIA_RPC_STR_MAX );
    SofiaDiscord_TruncateUtf8( out->small_text, SOFIA_RPC_STR_MAX );
}

static inline int SofiaDiscord_BuildPayload( const sofiaDiscordPresence_t *p, int pid, int64_t startEpoch, char *out, size_t outSize ) {
    char escDet[260], escSt[260], escLargeImg[128], escLargeTxt[260], escSmallImg[128], escSmallTxt[260];
    char assetsBuf[768];
    char partyBuf[128];

    if ( !p || !out || outSize == 0 ) return -1;

    SofiaDiscord_EscapeJson( p->details, escDet, sizeof( escDet ) );
    SofiaDiscord_EscapeJson( p->state, escSt, sizeof( escSt ) );
    SofiaDiscord_EscapeJson( p->large_image, escLargeImg, sizeof( escLargeImg ) );
    SofiaDiscord_EscapeJson( p->large_text, escLargeTxt, sizeof( escLargeTxt ) );
    SofiaDiscord_EscapeJson( p->small_image, escSmallImg, sizeof( escSmallImg ) );
    SofiaDiscord_EscapeJson( p->small_text, escSmallTxt, sizeof( escSmallTxt ) );

    if ( escSmallImg[0] ) {
        snprintf( assetsBuf, sizeof( assetsBuf ),
            ",\"assets\":{\"large_image\":\"%s\",\"large_text\":\"%s\",\"small_image\":\"%s\",\"small_text\":\"%s\"}",
            escLargeImg, escLargeTxt, escSmallImg, escSmallTxt );
    } else if ( escLargeImg[0] ) {
        snprintf( assetsBuf, sizeof( assetsBuf ),
            ",\"assets\":{\"large_image\":\"%s\",\"large_text\":\"%s\"}",
            escLargeImg, escLargeTxt );
    } else {
        assetsBuf[0] = '\0';
    }

    if ( p->party_max > 1 && p->party_size > 0 ) {
        snprintf( partyBuf, sizeof( partyBuf ),
            ",\"party\":{\"id\":\"mohaa_mp\",\"size\":[%d,%d]}",
            p->party_size, p->party_max );
    } else {
        partyBuf[0] = '\0';
    }

    return snprintf( out, outSize,
        "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%d,\"activity\":{\"details\":\"%s\",\"state\":\"%s\",\"timestamps\":{\"start\":%lld}%s%s}},\"nonce\":\"1\"}",
        pid, escDet, escSt, (long long)startEpoch, assetsBuf, partyBuf );
}

#ifdef __cplusplus
}
#endif

#endif /* CL_SOFIA_DISCORD_TABLES_MOHAA_H */
