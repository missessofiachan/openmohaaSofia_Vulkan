#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sofia/client/cl_sofia_discord_tables_mohaa.h"

static int is_valid_utf8( const char *s ) {
    const unsigned char *p = (const unsigned char *)s;
    while ( *p ) {
        if ( *p < 0x80 ) {
            p++;
        } else if ( ( *p & 0xE0 ) == 0xC0 ) {
            if ( ( p[1] & 0xC0 ) != 0x80 ) return 0;
            p += 2;
        } else if ( ( *p & 0xF0 ) == 0xE0 ) {
            if ( ( p[1] & 0xC0 ) != 0x80 || ( p[2] & 0xC0 ) != 0x80 ) return 0;
            p += 3;
        } else if ( ( *p & 0xF8 ) == 0xF0 ) {
            if ( ( p[1] & 0xC0 ) != 0x80 || ( p[2] & 0xC0 ) != 0x80 || ( p[3] & 0xC0 ) != 0x80 ) return 0;
            p += 4;
        } else {
            return 0;
        }
    }
    return 1;
}

static sofiaDiscordSnapshot_t make_base_snap( void ) {
    sofiaDiscordSnapshot_t s;
    memset( &s, 0, sizeof( s ) );
    s.conn_state  = 2;
    s.target_game = 0;
    s.gametype    = 0;
    s.skill       = 2; /* Hard */
    s.health      = 100;
    s.use_emojis      = 1;
    s.show_server     = 1;
    s.historical_no4t = 1;
    return s;
}

static void test_map_normalization_and_lookup( void ) {
    char norm[64];
    const sofiaMohaaMapEntry_t *m;

    SofiaDiscord_NormalizeMapName( "maps/m3l1a.bsp", norm, sizeof( norm ) );
    assert( strcmp( norm, "m3l1a" ) == 0 );

    SofiaDiscord_NormalizeMapName( "dm/mohdm6", norm, sizeof( norm ) );
    assert( strcmp( norm, "mohdm6" ) == 0 );

    SofiaDiscord_NormalizeMapName( "MP_KASSERLINE_TOW", norm, sizeof( norm ) );
    assert( strcmp( norm, "mp_kasserline_tow" ) == 0 );

    m = SofiaDiscord_LookupMap( "maps/m3l1a.bsp" );
    assert( m != NULL );
    assert( strcmp( m->level_name, "Omaha Beach: The Landing" ) == 0 );
    assert( strcmp( m->mission_group, "Operation Overlord" ) == 0 );
    assert( strcmp( m->protagonist, "Lt. Mike Powell" ) == 0 );

    /* Spearhead */
    m = SofiaDiscord_LookupMap( "t3l1" );
    assert( m != NULL && ( m->flags & MAP_FLAG_TANK ) );
    assert( strcmp( m->vehicle_label, "T-34" ) == 0 );
    assert( strcmp( m->protagonist, "Sgt. Jack Barnes" ) == 0 );

    /* Breakthrough */
    m = SofiaDiscord_LookupMap( "e1l3" );
    assert( m != NULL && ( m->flags & MAP_FLAG_UNDERCOVER ) );
    assert( strcmp( m->protagonist, "Sgt. John Baker" ) == 0 );

    /* Unknown modded map */
    assert( SofiaDiscord_LookupMap( "custom_omaha_v2" ) == NULL );
}

static void test_weapon_lookup_and_fallback( void ) {
    char shortName[64];
    char fullName[128];
    const sofiaMohaaWeaponEntry_t *w;
    size_t i;

    static const struct {
        const char *stem;
        const char *short_official;
        const char *full_official;
    } kExpected[] = {
        /* Pistols & Revolvers */
        { "colt45",              "Colt M1911A1",              "U.S. Pistol, Automatic, Cal. .45, M1911A1" },
        { "silencedpistol",      "High Standard HDM",         "High Standard Model HD Military (OSS)" },
        { "p38",                 "Walther Pistole 38 (P38)",  "Pistole 38 (Walther P38)" },
        { "webley_revolver",     "Webley Mk VI",              "Pistol, Revolver, Webley, No. 1 Mk VI" },
        { "nagant_revolver",     "Nagant M1895",              "7.62mm Revolver Model 1895 (Nagant)" },
        { "it_w_beretta",        "Beretta M1934",             "Pistola Beretta Modello 1934" },
        /* Submachine Guns & Suppressed Carbine */
        { "thompsonsmg",         "Thompson M1A1 Submachine Gun", "U.S. Submachine Gun, Cal. .45, M1A1" },
        { "mp40",                "Maschinenpistole 40 (MP 40)", "Maschinenpistole 40" },
        { "sten",                "Sten Mark II",              "Machine Carbine, 9mm, Sten Mk II" },
        { "ppsh_smg",            "Pistolet-Pulemyot Shpagina (PPSh-41)", "Pistolet-Pulemyot Shpagina 1941" },
        { "it_w_moschetto",      "Beretta MAB 38A",           "Moschetto Automatico Beretta Modello 38A" },
        { "delisle",             "De Lisle Carbine",          "De Lisle Commando Carbine (.45 ACP)" },
        /* Rifles & Sniper Rifles */
        { "m1_garand",           "M1 Garand",                 "U.S. Rifle, Caliber .30, M1" },
        { "springfield",         "M1903A4 Springfield",       "U.S. Rifle, Caliber .30, M1903A4" },
        { "kar98",               "Karabiner 98k",             "Mauser Karabiner 98 kurz" },
        { "kar98sniper",         "Karabiner 98k (Zf.39)",     "Mauser Karabiner 98 kurz (Zielfernrohr 39)" },
        { "g43",                 "Gewehr 43 (Zf.4)",          "Gewehr 43 (Zielfernrohr 4)" },
        { "enfield",             "Lee-Enfield No. 4 Mk I",    "Rifle, No. 4, Mk I (Lee-Enfield)" },
        { "uk_w_l42a1",          "Lee-Enfield No. 4 (T)",     "Rifle, No. 4, Mk I (T) (Lee-Enfield)" },
        { "mosin_nagant_rifle",  "Mosin-Nagant M91/30",       "7.62mm Mosin-Nagant Model 1891/30" },
        { "svt_rifle",           "Tokarev SVT-40 (PU)",       "Samozaryadnaya Vintovka Tokareva 1940 (PU)" },
        { "it_w_carcano",        "Carcano M1891",             "Fucile Modello 1891 (Carcano)" },
        /* Automatic Rifles, Shotgun, MGs & Anti-Tank */
        { "bar",                 "Browning Automatic Rifle (M1918A2)", "U.S. Automatic Rifle, Cal. .30, M1918A2" },
        { "mp44",                "Sturmgewehr 44 (StG 44)",   "Sturmgewehr 44 (MP 44)" },
        { "fg42",                "Fallschirmjaegergewehr 42 (FG 42)", "Fallschirmj\xC3\xA4gergewehr 42" },
        { "shotgun",             "Winchester Model 1912 Trench Gun", "Winchester Model 1912 Trench Gun" },
        { "uk_w_vickers",        "Vickers-Berthier Mk III",   "Vickers-Berthier Light Machine Gun Mk III" },
        { "it_w_breda",          "Breda Modello 30",          "Fucile Mitragliatore Breda Modello 30" },
        { "mg42carryable",       "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42" },
        { "bazooka",             "M1A1 Bazooka",              "Rocket Launcher, 2.36-inch, M1A1" },
        { "panzerschreck",       "RPzB 54 Panzerschreck",     "Raketenpanzerb\xC3\xBC""chse 54 \"Panzerschreck\"" },
        { "uk_w_piat",           "Projector, Infantry, Anti Tank (PIAT)", "Projector, Infantry, Anti Tank" },
        /* Grenades & Smoke */
        { "m2frag_grenade",      "Mk 2 Frag Grenade",         "Grenade, Hand, Fragmentation, Mk 2" },
        { "steilhandgranate",    "Stielhandgranate 24",       "Stielhandgranate Modell 24" },
        { "mills_grenade",       "No. 36M Mills Bomb",        "Grenade, Hand, No. 36M Mk I" },
        { "russian_f1_grenade",  "F-1 Frag Grenade",          "F-1 Hand Fragmentation Grenade" },
        { "it_w_bombamano",      "SRCM Mod. 35",              "Bomba a Mano SRCM Modello 35" },
        { "m18_smoke_grenade",   "M18 Smoke Grenade",         "Grenade, Hand, Smoke, M18" },
        { "nebelhandgranate",    "Nebelhandgranate 39",       "Nebelhandgranate 39 (Nebelkerze 39)" },
        { "rdg-1_smoke_grenade", "RDG-1 Smoke Grenade",       "Ruchnaya Dymovaya Granata RDG-1" },
        { "it_w_bombabreda",     "Breda Mod. 35",             "Bomba a Mano Breda Modello 35" },
        /* Emplaced Weapons, Artillery & Field Gear */
        { "mg42",                "Maschinengewehr 42 (MG 42)", "Maschinengewehr 42 (Mounted)" },
        { "30cal",               "M1919A4 Browning",          "Browning Machine Gun, Cal. .30, M1919A4" },
        { "it_w_breda38",        "Breda Mod. 38",             "Mitragliatrice Breda Modello 38" },
        { "dtm",                 "DTM",                       "7.62mm Degtyaryov Tank Machine Gun (DTM)" },
        { "spzb41",              "2.8 cm sPzB 41",            "2.8 cm schwere Panzerb\xC3\xBC""chse 41" },
        { "flak88",              "8.8 cm FlaK 36",            "8.8 cm Flugabwehrkanone 36" },
        { "flakvierling",        "Flakvierling 38",           "2 cm Flakvierling 38" },
        { "nebelwerfer",         "Nebelwerfer 41",            "15 cm Nebelwerfer 41" },
        { "mortar",              "Granatwerfer 34",           "8 cm Granatwerfer 34" },
        { "cannone47",           "Cannone 47/32",             "Cannone da 47/32 Modello 1935" },
        { "minedetector",        "Sweeping Mines (SCR-625)",  "Detector Set SCR-625" },
        { "binoculars",          "Binoculars",                "M3 6\xC3\x97""30 Field Binoculars" },
        { "papers",              "ID Papers",                 "Forged Wehrmacht Identification Papers" },
    };

    for ( i = 0; i < sizeof( kExpected ) / sizeof( kExpected[0] ); i++ ) {
        w = SofiaDiscord_LookupWeapon( kExpected[i].stem, 1, shortName, sizeof( shortName ), fullName, sizeof( fullName ) );
        assert( w != NULL );
        assert( strcmp( shortName, kExpected[i].short_official ) == 0 );
        assert( strcmp( fullName, kExpected[i].full_official ) == 0 );
        assert( strstr( shortName, "Springfield '03" ) == NULL );
        assert( strstr( shortName, "M1903/A5" ) == NULL );
        assert( strstr( fullName, "Springfield '03" ) == NULL );
        assert( strstr( fullName, "M1903/A5" ) == NULL );
    }

    w = SofiaDiscord_LookupWeapon( "uk_w_l42a1", 0, shortName, sizeof( shortName ), fullName, sizeof( fullName ) );
    assert( w != NULL );
    assert( strcmp( shortName, "Lee-Enfield No. 4 (T)" ) == 0 );
    assert( strcmp( fullName, "Rifle, No. 4, Mk I (T) (Lee-Enfield)" ) == 0 );

    w = SofiaDiscord_LookupWeapon( "models/weapons/custom_super_rifle.tik", 1, shortName, sizeof( shortName ), fullName, sizeof( fullName ) );
    assert( w == NULL );
    assert( strcmp( shortName, "Custom Super Rifle" ) == 0 );
    assert( strcmp( fullName, "Custom Super Rifle" ) == 0 );

    {
        static const struct { const char *alias; const char *canonical; } aliases[] = {
            { "MP 40", "mp40" }, { "MP 44", "mp44" }, { "StG44", "mp44" },
            { "StG 44", "mp44" }, { "FG 42", "fg42" }, { "G 43", "g43" },
            { "Sten Mark II", "sten" }, { "PPSH SMG", "ppsh_smg" },
            { "Mosin Nagant Rifle", "mosin_nagant_rifle" },
            { "Portable MG42", "mg42carryable" }, { "Packed MG42 Turret", "mg42carryable" },
            { "SDKFZMG42", "mg42" }, { "Jeep .30 Cal", "30cal" }, { ".30 Cal", "30cal" },
            { "PzB41 Anti-Tank", "spzb41" }, { "Flak 88", "flak88" },
            { "AA Gun (Flakvierling 38)", "flakvierling" }
        };
        char canonical[64];
        for ( i = 0; i < sizeof( aliases ) / sizeof( aliases[0] ); i++ ) {
            assert( SofiaDiscord_LookupWeapon( aliases[i].alias, 1, shortName, sizeof( shortName ), NULL, 0 ) );
            assert( SofiaDiscord_LookupWeapon( aliases[i].canonical, 1, canonical, sizeof( canonical ), NULL, 0 ) );
            assert( strcmp( shortName, canonical ) == 0 );
        }
    }
}

static void test_presence_formatting_sp_and_mp( void ) {
    sofiaDiscordSnapshot_t s;
    sofiaDiscordPresence_t p;

    /* Main Menu */
    s = make_base_snap();
    s.conn_state = 0;
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.details, "Main Menu" ) != NULL );
    assert( strstr( p.state, "Allied Assault" ) != NULL );
    assert( strcmp( p.large_image, "mohaa" ) == 0 );

    /* Briefing */
    s = make_base_snap();
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "briefing3" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.details, "Briefing: Operation Overlord" ) != NULL );

    /* Loading */
    s = make_base_snap();
    s.conn_state = 1;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "t1l1" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.details, "Loading: Normandy" ) != NULL );

    /* SP Normal */
    s = make_base_snap();
    s.health = 74;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m3l1a" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "m1_garand" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.details, "Omaha Beach: The Landing" ) != NULL );
    assert( strstr( p.state, "Hard" ) != NULL && strstr( p.state, "74%" ) != NULL && strstr( p.state, "M1 Garand" ) != NULL );

    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "MP40" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Maschinenpistole 40 (MP 40)" ) != NULL );

    /* SP Undercover */
    s = make_base_snap();
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m2l2b" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "papers" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Undercover" ) != NULL && strstr( p.state, "ID Papers" ) != NULL );

    /* SP King Tiger */
    s = make_base_snap();
    s.is_vehicle = 1;
    s.vehicle_health = 500;
    s.health = 88;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m5l2b" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Driving King Tiger" ) != NULL );

    /* SP Turret */
    s = make_base_snap();
    s.is_turret = 1;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m3l1a" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "mg42" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Manning Maschinengewehr 42 (MG 42)" ) != NULL );

    /* SP Mine Detector */
    s = make_base_snap();
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "e1l1" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "minedetector" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Sweeping Mines (SCR-625)" ) != NULL );
    assert( strstr( p.small_text, "Detector Set SCR-625" ) != NULL );

    /* SP Springfield M1903A4 dual-level */
    s = make_base_snap();
    s.health = 85;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m5l1a" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "springfield" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "M1903A4 Springfield" ) != NULL );
    assert( strstr( p.small_text, "U.S. Rifle, Caliber .30, M1903A4" ) != NULL );

    /* SP Paused & KIA */
    s = make_base_snap();
    s.is_paused = 1;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m1l1" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "colt45" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Paused" ) != NULL );

    s.is_paused = 0;
    s.is_dead = 1;
    s.health = 0;
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "KIA" ) != NULL );

    /* Emojis off: no leading/double spaces */
    s = make_base_snap();
    s.use_emojis = 0;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "m3l1a" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "m1_garand" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( p.details[0] != ' ' );
    assert( strstr( p.state, "  " ) == NULL );
    assert( strstr( p.state, "100% HP" ) != NULL );

    /* MP Alive + Privacy */
    s = make_base_snap();
    s.target_game = 2;
    s.gametype = 5; /* Tug of War */
    s.team = 3;     /* Allies */
    s.kills = 12;
    s.player_count = 14;
    s.max_clients = 32;
    s.show_server = 0;
    SofiaDiscord_CopyStr( s.mapname, sizeof( s.mapname ), "mp_kasserline_tow" );
    SofiaDiscord_CopyStr( s.hostname, sizeof( s.hostname ), "^1Sofia ^2Server" );
    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "thompsonsmg" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.details, "Tug of War: Kasserine" ) != NULL );
    assert( strstr( p.state, "Allies" ) != NULL && strstr( p.state, "12K" ) != NULL );
    assert( strstr( p.large_text, "Sofia" ) == NULL );
    assert( p.party_size == 14 && p.party_max == 32 );

    SofiaDiscord_CopyStr( s.weapon_raw, sizeof( s.weapon_raw ), "StG 44" );
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Sturmgewehr 44 (StG 44)" ) != NULL );

    /* MP Spectator */
    s.is_spectating = 1;
    SofiaDiscord_FormatPresence( &s, &p );
    assert( strstr( p.state, "Spectating" ) != NULL );
}

static void test_sanitization_and_utf8_truncation( void ) {
    char clean[128];
    char esc[256];
    char utf8buf[200];
    size_t i;

    SofiaDiscord_SanitizeString( "^1Red ^7White ^^Caret\x07", clean, sizeof( clean ) );
    assert( strcmp( clean, "Red White ^Caret" ) == 0 );

    SofiaDiscord_EscapeJson( "a\"b\\c\nd", esc, sizeof( esc ) );
    assert( strcmp( esc, "a\\\"b\\\\c\\nd" ) == 0 );

    /* Fill 126 ASCII bytes + a 4-byte emoji (total 130 bytes) -> must truncate cleanly to 126 bytes */
    for ( i = 0; i < 126; i++ ) {
        utf8buf[i] = 'A';
    }
    utf8buf[126] = '\xF0';
    utf8buf[127] = '\x9F';
    utf8buf[128] = '\xAA';
    utf8buf[129] = '\x96';
    utf8buf[130] = '\0';

    SofiaDiscord_TruncateUtf8( utf8buf, SOFIA_RPC_STR_MAX );
    assert( strlen( utf8buf ) == 126 );
    assert( is_valid_utf8( utf8buf ) );
}

int main( void ) {
    char s[64], f[128];
    test_map_normalization_and_lookup();
    test_weapon_lookup_and_fallback();
    assert( SofiaDiscord_LookupWeapon( "Colt 45", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Colt M1911A1" ) == 0 );
    assert( SofiaDiscord_LookupWeapon( "Thompson", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Thompson M1A1 Submachine Gun" ) == 0 );
    assert( SofiaDiscord_LookupWeapon( "Mauser KAR 98K", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Karabiner 98k" ) == 0 );
    assert( SofiaDiscord_LookupWeapon( "KAR98 - Sniper", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Karabiner 98k (Zf.39)" ) == 0 );
    assert( SofiaDiscord_LookupWeapon( "MP44", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Sturmgewehr 44 (StG 44)" ) == 0 );
    assert( SofiaDiscord_LookupWeapon( "Enfield L42A1", 1, s, sizeof( s ), f, sizeof( f ) ) != NULL );
    assert( strcmp( s, "Lee-Enfield No. 4 (T)" ) == 0 );
    test_presence_formatting_sp_and_mp();
    test_sanitization_and_utf8_truncation();
    printf( "test_sofia_discord_rpc: ALL TESTS PASSED\n" );
    return 0;
}
