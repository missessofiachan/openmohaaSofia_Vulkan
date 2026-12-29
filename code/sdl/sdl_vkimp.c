#ifdef USE_INTERNAL_SDL_HEADERS
#	include "SDL.h"
#	include "SDL_vulkan.h"
#else
#	include <SDL3/SDL.h>
#	include <SDL3/SDL_vulkan.h>
#endif

#include "../renderercommon/tr_common.h"
#include "../sys/sys_local.h"
#include "sdl_window.h"
#include "../renderervk/vk.h"

static qboolean s_vulkanLibLoaded = qfalse;

static qboolean VKimp_CreateSurface(VkInstance instance, VkSurfaceKHR *outSurface, void *userData)
{
	(void)userData;
	if ( !SDL_window )
	{
		return qfalse;
	}
	if ( !SDL_Vulkan_CreateSurface( SDL_window, instance, NULL, outSurface ) )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError() );
		return qfalse;
	}
	return qtrue;
}

qboolean VKimp_Init( void )
{
	sdlWindowConfig_t winCfg;
	rserr_t modeErr;
	PFN_vkGetInstanceProcAddr getInstanceProcAddr;
	Uint32 extCount = 0;
	const char * const *exts;
	qboolean fullscreen;

	ri.Printf( PRINT_DEVELOPER, "VKimp_Init()\n" );

	SDL_Window_RegisterCvars();

	if ( !SDL_Window_InitVideo() )
	{
		return qfalse;
	}

	if ( !SDL_Vulkan_LoadLibrary( NULL ) )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_LoadLibrary failed: %s\n", SDL_GetError() );
		return qfalse;
	}
	s_vulkanLibLoaded = qtrue;

	getInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
	if ( !getInstanceProcAddr )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_GetVkGetInstanceProcAddr failed: %s\n", SDL_GetError() );
		SDL_Vulkan_UnloadLibrary();
		s_vulkanLibLoaded = qfalse;
		return qfalse;
	}

	fullscreen = SDL_Window_SanitizeFullscreen( r_fullscreen->integer ? qtrue : qfalse );
	modeErr = SDL_Window_PrepareMode( r_mode->integer, fullscreen, r_noborder->integer ? qtrue : qfalse, SDL_WINDOW_VULKAN, &winCfg );
	if ( modeErr != RSERR_OK )
	{
		modeErr = SDL_Window_PrepareMode( R_MODE_FALLBACK, qfalse, qfalse, SDL_WINDOW_VULKAN, &winCfg );
		if ( modeErr != RSERR_OK )
		{
			SDL_Vulkan_UnloadLibrary();
			s_vulkanLibLoaded = qfalse;
			return qfalse;
		}
		fullscreen = qfalse;
	}

	if ( !SDL_Window_Create( &winCfg ) )
	{
		SDL_Vulkan_UnloadLibrary();
		s_vulkanLibLoaded = qfalse;
		return qfalse;
	}

	SDL_Window_Finalize( fullscreen );

	exts = SDL_Vulkan_GetInstanceExtensions( &extCount );
	if ( !exts || extCount == 0 )
	{
		ri.Printf( PRINT_ALL, "SDL_Vulkan_GetInstanceExtensions failed: %s\n", SDL_GetError() );
		SDL_Window_Destroy();
		SDL_Vulkan_UnloadLibrary();
		s_vulkanLibLoaded = qfalse;
		return qfalse;
	}

	if ( !VK_Init( getInstanceProcAddr, exts, extCount, VKimp_CreateSurface, NULL ) )
	{
		ri.Printf( PRINT_ALL, "VK_Init failed\n" );
		SDL_Window_Destroy();
		SDL_Vulkan_UnloadLibrary();
		s_vulkanLibLoaded = qfalse;
		return qfalse;
	}

	SDL_Window_ShowAndDetectModes();
	SDL_Window_InitInput();

	return qtrue;
}

void VKimp_EndFrame( void )
{
	VK_EndFrame();
	SDL_Window_HandleFullscreenToggle();
}

void VKimp_Shutdown( void )
{
	VK_Shutdown();
	if ( s_vulkanLibLoaded )
	{
		SDL_Vulkan_UnloadLibrary();
		s_vulkanLibLoaded = qfalse;
	}
	SDL_Window_Shutdown();
}

void VKimp_Minimize( void )
{
	SDL_Window_Minimize();
}

void VKimp_SetGamma( unsigned char red[256], unsigned char green[256], unsigned char blue[256] )
{
	(void)red;
	(void)green;
	(void)blue;
}
