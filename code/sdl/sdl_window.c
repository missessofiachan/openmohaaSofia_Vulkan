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

#include <stdlib.h>
#include <math.h>

#include "sdl_window.h"
#include "sdl_icon.h"

SDL_Window *SDL_window = NULL;
static Uint64 s_windowGraphicsFlags = 0;

cvar_t *r_allowResize;
cvar_t *r_centerWindow;
cvar_t *r_sdlDriver;

/*
===============
SDL_Window_CompareModes
===============
*/
static int SDL_Window_CompareModes( const void *a, const void *b )
{
	const float ASPECT_EPSILON = 0.001f;
	SDL_Rect *modeA = (SDL_Rect *)a;
	SDL_Rect *modeB = (SDL_Rect *)b;
	float aspectA = (float)modeA->w / (float)modeA->h;
	float aspectB = (float)modeB->w / (float)modeB->h;
	int areaA = modeA->w * modeA->h;
	int areaB = modeB->w * modeB->h;
	float aspectDiffA = fabs( aspectA - displayAspect );
	float aspectDiffB = fabs( aspectB - displayAspect );
	float aspectDiffsDiff = aspectDiffA - aspectDiffB;

	if( aspectDiffsDiff > ASPECT_EPSILON )
		return 1;
	else if( aspectDiffsDiff < -ASPECT_EPSILON )
		return -1;
	else
		return areaA - areaB;
}

/*
===============
SDL_Window_DetectAvailableModes
===============
*/
static void SDL_Window_DetectAvailableModes( void )
{
	int i, j;
	char buf[ MAX_STRING_CHARS ] = { 0 };
	int numSDLModes;
	SDL_Rect *modes;
	int numModes = 0;

	SDL_DisplayID display = SDL_GetDisplayForWindow( SDL_window );
	const SDL_DisplayMode *windowModePtr;
	SDL_DisplayMode **sdlModes;
	if( !display )
	{
		ri.Printf( PRINT_WARNING, "Couldn't get window display index, no resolutions detected: %s\n", SDL_GetError() );
		return;
	}
	sdlModes = SDL_GetFullscreenDisplayModes( display, &numSDLModes );
	windowModePtr = SDL_GetWindowFullscreenMode( SDL_window );
	if( !windowModePtr )
		windowModePtr = SDL_GetDesktopDisplayMode( display );

	if( !windowModePtr || !sdlModes || numSDLModes <= 0 )
	{
		if( sdlModes ) SDL_free( sdlModes );
		ri.Printf( PRINT_WARNING, "Couldn't get window display mode, no resolutions detected: %s\n", SDL_GetError() );
		return;
	}

	modes = SDL_calloc( (size_t)numSDLModes, sizeof( SDL_Rect ) );
	if ( !modes )
	{
		SDL_free( sdlModes );
		ri.Error( ERR_FATAL, "Out of memory" );
	}

	for( i = 0; i < numSDLModes; i++ )
	{
		const SDL_DisplayMode *mode = sdlModes[i];
		if( !mode )
			continue;

		if( !mode->w || !mode->h )
		{
			ri.Printf( PRINT_ALL, "Display supports any resolution\n" );
			SDL_free( modes );
			SDL_free( sdlModes );
			return;
		}

		if( windowModePtr->format != mode->format )
			continue;

		// SDL can give the same resolution with different refresh rates.
		// Only list resolution once.
		for( j = 0; j < numModes; j++ )
		{
			if( mode->w == modes[ j ].w && mode->h == modes[ j ].h )
				break;
		}

		if( j != numModes )
			continue;

		modes[ numModes ].w = mode->w;
		modes[ numModes ].h = mode->h;
		numModes++;
	}
	SDL_free( sdlModes );

	if( numModes > 1 )
		qsort( modes, numModes, sizeof( SDL_Rect ), SDL_Window_CompareModes );

	for( i = 0; i < numModes; i++ )
	{
		const char *newModeString = va( "%ux%u ", modes[ i ].w, modes[ i ].h );

		if( strlen( newModeString ) < (int)sizeof( buf ) - strlen( buf ) )
			Q_strcat( buf, sizeof( buf ), newModeString );
		else
			ri.Printf( PRINT_WARNING, "Skipping mode %ux%u, buffer too small\n", modes[ i ].w, modes[ i ].h );
	}

	if( *buf )
	{
		buf[ strlen( buf ) - 1 ] = 0;
		ri.Printf( PRINT_ALL, "Available modes: '%s'\n", buf );
		ri.Cvar_Set( "r_availableModes", buf );
	}
	SDL_free( modes );
}

/*
===============
SDL_Window_RegisterCvars
===============
*/
void SDL_Window_RegisterCvars( void )
{
	r_sdlDriver = ri.Cvar_Get( "r_sdlDriver", "", CVAR_ROM );
	r_allowResize = ri.Cvar_Get( "r_allowResize", "0", CVAR_ARCHIVE | CVAR_LATCH );
	r_centerWindow = ri.Cvar_Get( "r_centerWindow", "0", CVAR_ARCHIVE | CVAR_LATCH );

	if( ri.Cvar_VariableIntegerValue( "com_abnormalExit" ) )
	{
		ri.Cvar_Set( "r_mode", va( "%d", R_MODE_FALLBACK ) );
		ri.Cvar_Set( "r_fullscreen", "0" );
		ri.Cvar_Set( "r_centerWindow", "0" );
		ri.Cvar_Set( "com_abnormalExit", "0" );
	}
}

/*
===============
SDL_Window_InitVideo
===============
*/
qboolean SDL_Window_InitVideo( void )
{
	if (!SDL_WasInit(SDL_INIT_VIDEO))
	{
		const char *driverName;

		if (!SDL_Init(SDL_INIT_VIDEO))
		{
			ri.Printf( PRINT_ALL, "SDL_Init( SDL_INIT_VIDEO ) FAILED (%s)\n", SDL_GetError());
			return qfalse;
		}

		driverName = SDL_GetCurrentVideoDriver( );
		ri.Printf( PRINT_ALL, "SDL using driver \"%s\"\n", driverName );
		ri.Cvar_Set( "r_sdlDriver", driverName );
	}

	return qtrue;
}

/*
===============
SDL_Window_SanitizeFullscreen
===============
*/
qboolean SDL_Window_SanitizeFullscreen( qboolean fullscreen )
{
	if (fullscreen && ri.Cvar_VariableIntegerValue( "in_nograb" ) )
	{
		ri.Printf( PRINT_ALL, "Fullscreen not allowed with in_nograb 1\n");
		ri.Cvar_Set( "r_fullscreen", "0" );
		r_fullscreen->modified = qfalse;
		return qfalse;
	}

	return fullscreen;
}

/*
===============
SDL_Window_PrepareMode
===============
*/
rserr_t SDL_Window_PrepareMode( int mode, qboolean fullscreen, qboolean noborder, Uint64 graphicsFlag, sdlWindowConfig_t *outCfg )
{
	SDL_DisplayID display = 0;

	Com_Memset( outCfg, 0, sizeof( *outCfg ) );
	outCfg->windowFlags = SDL_WINDOW_HIDDEN | graphicsFlag | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	outCfg->x = SDL_WINDOWPOS_UNDEFINED;
	outCfg->y = SDL_WINDOWPOS_UNDEFINED;
	outCfg->fullscreen = fullscreen;

	if ( r_allowResize->integer )
		outCfg->windowFlags |= SDL_WINDOW_RESIZABLE;

	// If a window exists, note its display index
	if( SDL_window != NULL )
	{
		display = SDL_GetDisplayForWindow( SDL_window );
		if( !display )
		{
			ri.Printf( PRINT_DEVELOPER, "SDL_GetDisplayForWindow() failed: %s\n", SDL_GetError() );
			display = SDL_GetPrimaryDisplay();
		}
	}
	else
	{
		display = SDL_GetPrimaryDisplay();
	}

	{
		const SDL_DisplayMode *desktopModePtr = SDL_GetDesktopDisplayMode( display );
		if( desktopModePtr != NULL )
		{
			outCfg->desktopMode = *desktopModePtr;
			displayAspect = (float)outCfg->desktopMode.w / (float)outCfg->desktopMode.h;

			ri.Printf( PRINT_ALL, "Display aspect: %.3f\n", displayAspect );
		}
		else
		{
			ri.Printf( PRINT_ALL,
				"Cannot determine display aspect, assuming 1.333\n" );
		}
	}

	ri.Printf (PRINT_ALL, "...setting mode %d:", mode );

	if (mode == -2)
	{
		// use desktop video resolution (physical pixels)
		if( outCfg->desktopMode.h > 0 )
		{
			float density = ( outCfg->desktopMode.pixel_density > 0.0f ) ? outCfg->desktopMode.pixel_density : 1.0f;
			glConfig.vidWidth = (int)( (float)outCfg->desktopMode.w * density + 0.5f );
			glConfig.vidHeight = (int)( (float)outCfg->desktopMode.h * density + 0.5f );
		}
		else
		{
			glConfig.vidWidth = 640;
			glConfig.vidHeight = 480;
			ri.Printf( PRINT_ALL,
					"Cannot determine display resolution, assuming 640x480\n" );
		}

		glConfig.windowAspect = (float)glConfig.vidWidth / (float)glConfig.vidHeight;
	}
	else if ( !R_GetModeInfo( &glConfig.vidWidth, &glConfig.vidHeight, &glConfig.windowAspect, mode ) )
	{
		ri.Printf( PRINT_ALL, " invalid mode\n" );
		return RSERR_INVALID_MODE;
	}
	ri.Printf( PRINT_ALL, " %d %d\n", glConfig.vidWidth, glConfig.vidHeight);

	// Center window (in logical points)
	if( r_centerWindow->integer && !fullscreen )
	{
		float density = ( outCfg->desktopMode.pixel_density > 0.0f ) ? outCfg->desktopMode.pixel_density : 1.0f;
		int winW = (int)( (float)glConfig.vidWidth / density + 0.5f );
		int winH = (int)( (float)glConfig.vidHeight / density + 0.5f );
		outCfg->x = ( outCfg->desktopMode.w / 2 ) - ( winW / 2 );
		outCfg->y = ( outCfg->desktopMode.h / 2 ) - ( winH / 2 );
	}

	if( SDL_window != NULL )
	{
		SDL_GetWindowPosition( SDL_window, &outCfg->x, &outCfg->y );
		ri.Printf( PRINT_DEVELOPER, "Existing window at %dx%d before being destroyed\n", outCfg->x, outCfg->y );
	}

	if( fullscreen )
	{
		outCfg->windowFlags |= SDL_WINDOW_FULLSCREEN;
		glConfig.isFullscreen = qtrue;
	}
	else
	{
		if( noborder )
			outCfg->windowFlags |= SDL_WINDOW_BORDERLESS;

		glConfig.isFullscreen = qfalse;
	}

	return RSERR_OK;
}

/*
===============
SDL_Window_Destroy
===============
*/
void SDL_Window_Destroy( void )
{
	if( SDL_window != NULL )
	{
		SDL_DestroyWindow( SDL_window );
		SDL_window = NULL;
	}
	s_windowGraphicsFlags = 0;
}

/*
===============
SDL_Window_Create
===============
*/
SDL_Window *SDL_Window_Create( const sdlWindowConfig_t *cfg )
{
	float density = ( cfg->desktopMode.pixel_density > 0.0f ) ? cfg->desktopMode.pixel_density : 1.0f;
	int winW = cfg->fullscreen && cfg->desktopMode.w > 0 ? cfg->desktopMode.w : (int)( (float)glConfig.vidWidth / density + 0.5f );
	int winH = cfg->fullscreen && cfg->desktopMode.h > 0 ? cfg->desktopMode.h : (int)( (float)glConfig.vidHeight / density + 0.5f );

	if( SDL_window != NULL )
	{
		SDL_Window_Destroy();
	}

	if( ( SDL_window = SDL_CreateWindow( CLIENT_WINDOW_TITLE,
			winW, winH, cfg->windowFlags ) ) == NULL )
	{
		ri.Printf( PRINT_DEVELOPER, "SDL_CreateWindow failed: %s\n", SDL_GetError( ) );
		return NULL;
	}

	s_windowGraphicsFlags = cfg->windowFlags & ( SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN );

	if ( !cfg->fullscreen && cfg->x != SDL_WINDOWPOS_UNDEFINED && cfg->y != SDL_WINDOWPOS_UNDEFINED ) {
		SDL_SetWindowPosition( SDL_window, cfg->x, cfg->y );
	}
	SDL_GetWindowSizeInPixels( SDL_window, &glConfig.vidWidth, &glConfig.vidHeight );

	return SDL_window;
}

/*
===============
SDL_Window_Finalize
===============
*/
void SDL_Window_Finalize( qboolean fullscreen )
{
	SDL_Surface *icon = NULL;

	if( !SDL_window )
		return;

	if( fullscreen )
	{
		SDL_SetWindowFullscreenMode( SDL_window, NULL );
		SDL_SetWindowFullscreen( SDL_window, true );
		SDL_SyncWindow( SDL_window );
		SDL_GetWindowSizeInPixels( SDL_window, &glConfig.vidWidth, &glConfig.vidHeight );
	}

#ifdef USE_ICON
	icon = SDL_CreateSurfaceFrom(
			CLIENT_WINDOW_ICON.width,
			CLIENT_WINDOW_ICON.height,
			SDL_PIXELFORMAT_ABGR8888,
			(void *)CLIENT_WINDOW_ICON.pixel_data,
			CLIENT_WINDOW_ICON.bytes_per_pixel * CLIENT_WINDOW_ICON.width
			);
	if( icon )
	{
		SDL_SetWindowIcon( SDL_window, icon );
		SDL_DestroySurface( icon );
	}
#else
	(void)icon;
#endif
}

/*
===============
SDL_Window_ShowAndDetectModes
===============
*/
void SDL_Window_ShowAndDetectModes( void )
{
	if( !SDL_window )
		return;

	SDL_ShowWindow( SDL_window );
	SDL_Window_DetectAvailableModes();
}

/*
===============
SDL_Window_InitInput
===============
*/
void SDL_Window_InitInput( void )
{
	ri.Cvar_Get( "r_availableModes", "", CVAR_ROM );

	// This depends on SDL_INIT_VIDEO, hence having it here
	ri.IN_Init( SDL_window );
}

/*
===============
SDL_Window_HandleFullscreenToggle
===============
*/
void SDL_Window_HandleFullscreenToggle( void )
{
	if( r_fullscreen->modified )
	{
		int         fullscreen;
		qboolean    needToToggle;
		qboolean    sdlToggled = qfalse;

		// Find out the current state
		fullscreen = !!( SDL_GetWindowFlags( SDL_window ) & SDL_WINDOW_FULLSCREEN );

		if( r_fullscreen->integer && ri.Cvar_VariableIntegerValue( "in_nograb" ) )
		{
			ri.Printf( PRINT_ALL, "Fullscreen not allowed with in_nograb 1\n");
			ri.Cvar_Set( "r_fullscreen", "0" );
			r_fullscreen->modified = qfalse;
		}

		// Is the state we want different from the current state?
		needToToggle = !!r_fullscreen->integer != fullscreen;

		if( needToToggle )
		{
			if ( r_fullscreen->integer ) {
				SDL_SetWindowFullscreenMode( SDL_window, NULL );
			}
			sdlToggled = SDL_SetWindowFullscreen( SDL_window, r_fullscreen->integer != 0 ) ? qtrue : qfalse;

			// SDL_WM_ToggleFullScreen didn't work, so do it the slow way
			if( !sdlToggled )
				ri.Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");

			ri.IN_Restart( );
		}

		r_fullscreen->modified = qfalse;
	}
}

/*
===============
SDL_Window_Minimize
===============
*/
void SDL_Window_Minimize( void )
{
	if( SDL_window )
		SDL_MinimizeWindow( SDL_window );
}

/*
===============
SDL_Window_Shutdown
===============
*/
void SDL_Window_Shutdown( void )
{
	ri.IN_Shutdown();
	SDL_Window_Destroy();
	SDL_QuitSubSystem( SDL_INIT_VIDEO );
}
