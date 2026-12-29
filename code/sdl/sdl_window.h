/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
#ifndef SDL_WINDOW_H
#define SDL_WINDOW_H

#ifdef USE_INTERNAL_SDL_HEADERS
#	include "SDL.h"
#else
#	include <SDL3/SDL.h>
#endif

#include "../renderercommon/tr_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define R_MODE_FALLBACK 3 // 640 * 480

typedef enum
{
	RSERR_OK,

	RSERR_INVALID_FULLSCREEN,
	RSERR_INVALID_MODE,

	RSERR_UNKNOWN
} rserr_t;

typedef struct sdlWindowConfig_s {
	SDL_DisplayMode desktopMode;
	Uint64          windowFlags;
	int             x;
	int             y;
	qboolean        fullscreen;
} sdlWindowConfig_t;

extern SDL_Window *SDL_window;
extern cvar_t *r_allowResize;
extern cvar_t *r_centerWindow;
extern cvar_t *r_sdlDriver;

void        SDL_Window_RegisterCvars( void );
qboolean    SDL_Window_InitVideo( void );
qboolean    SDL_Window_SanitizeFullscreen( qboolean fullscreen );
rserr_t     SDL_Window_PrepareMode( int mode, qboolean fullscreen, qboolean noborder, Uint64 graphicsFlag, sdlWindowConfig_t *outCfg );
SDL_Window *SDL_Window_Create( const sdlWindowConfig_t *cfg );
void        SDL_Window_Destroy( void );
void        SDL_Window_Finalize( qboolean fullscreen );
void        SDL_Window_ShowAndDetectModes( void );
void        SDL_Window_InitInput( void );
void        SDL_Window_HandleFullscreenToggle( void );
void        SDL_Window_Minimize( void );
void        SDL_Window_Shutdown( void );

#ifdef __cplusplus
}
#endif

#endif
