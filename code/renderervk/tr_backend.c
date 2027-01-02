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
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
#include "tr_local.h"
#include "vk_depth_math.h"
#include "../sofia/renderervk/vk_sofia_ao_split.h"
#include "../sofia/renderervk/vk_sofia_tonemap.h"

#ifndef GL_SAMPLE_ALPHA_TO_COVERAGE
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#endif

backEndData_t	*backEndData;
backEndState_t	backEnd;


static float	s_flipMatrix[16] = {
	// convert from our coordinate system (looking down X)
	// to OpenGL's coordinate system (looking down -Z)
	0, 0, -1, 0,
	-1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 0, 1
};

void GL_SetFogColor(const vec4_t fColor) {
	glState.fFogColor[0] = fColor[0];
	glState.fFogColor[1] = fColor[1];
	glState.fFogColor[2] = fColor[2];
	glState.fFogColor[3] = fColor[3];

	if (!(glState.glStateBits & GLS_FOG_COLOR)) {
	}
}

/*
** GL_Bind
*/
void GL_Bind( image_t *image ) {
	int texnum;

	if ( !image ) {
		ri.Printf( PRINT_WARNING, "GL_Bind: NULL image\n" );
		texnum = tr.defaultImage->texnum;
	} else {
		texnum = image->texnum;
		image->UseCount++;
	}

	if ( r_nobind->integer && tr.dlightImage ) {		// performance evaluation option
		texnum = tr.dlightImage->texnum;
	}

	if ( glState.currenttextures[glState.currenttmu] != texnum ) {
		if (image) {
			image->frameUsed = tr.frameCount;
		}
		glState.currenttextures[glState.currenttmu] = texnum;
	}
}

/*
** GL_SelectTexture
*/
void GL_SelectTexture( int unit )
{
	if ( glState.currenttmu == unit )
	{
		return;
	}

	if ( unit == 0 )
	{
		GLimp_LogComment( "glActiveTextureARB( GL_TEXTURE0_ARB )\n" );
		GLimp_LogComment( "glClientActiveTextureARB( GL_TEXTURE0_ARB )\n" );
	}
	else if ( unit == 1 )
	{
		GLimp_LogComment( "glActiveTextureARB( GL_TEXTURE1_ARB )\n" );
		GLimp_LogComment( "glClientActiveTextureARB( GL_TEXTURE1_ARB )\n" );
	} else {
		ri.Error( ERR_DROP, "GL_SelectTexture: unit = %i", unit );
	}

	glState.currenttmu = unit;
}


/*
** GL_BindMultitexture
*/
void GL_BindMultitexture( image_t *image0, GLuint env0, image_t *image1, GLuint env1 ) {
	int		texnum0, texnum1;

	texnum0 = image0->texnum;
	texnum1 = image1->texnum;

	if ( r_nobind->integer && tr.dlightImage ) {		// performance evaluation option
		texnum0 = texnum1 = tr.dlightImage->texnum;
	}

	if ( glState.currenttextures[1] != texnum1 ) {
		GL_SelectTexture( 1 );
		image1->frameUsed = tr.frameCount;
		glState.currenttextures[1] = texnum1;
	}
	if ( glState.currenttextures[0] != texnum0 ) {
		GL_SelectTexture( 0 );
		image0->frameUsed = tr.frameCount;
		glState.currenttextures[0] = texnum0;
	}
}


/*
** GL_Cull
*/
void GL_Cull( int cullType ) {
	if ( glState.faceCulling == cullType ) {
		return;
	}

	glState.faceCulling = cullType;

	if ( cullType == CT_TWO_SIDED ) 
	{
	} 
	else 
	{

		if ( cullType == CT_BACK_SIDED )
		{
			if ( backEnd.viewParms.isMirror )
			{
			}
			else
			{
			}
		}
		else
		{
			if ( backEnd.viewParms.isMirror )
			{
			}
			else
			{
			}
		}
	}
}

/*
** GL_TexEnv
*/
void GL_TexEnv( int env )
{
	if ( env == glState.texEnv[glState.currenttmu] )
	{
		return;
	}

	glState.texEnv[glState.currenttmu] = env;


	switch ( env )
	{
	case GL_MODULATE:
		break;
	case GL_REPLACE:
		break;
	case GL_DECAL:
		break;
	case GL_ADD:
		break;
	case GL_COMBINE4_NV:
	case GL_COMBINE:
		break;
	default:
		ri.Error( ERR_DROP, "GL_TexEnv: invalid env '%d' passed\n", env );
		break;
	}
}

/*
** GL_State
**
** This routine is responsible for setting the most commonly changed state
** in Q3.
*/
void GL_State( unsigned long stateBits )
{
	unsigned long diff = glState.glStateBits ^ (glState.externalSetState | stateBits);

	if ( !diff )
	{
		return;
	}

	//
	// check depthFunc bits
	//
	if ( diff & GLS_DEPTHFUNC_EQUAL )
	{
		if ( stateBits & GLS_DEPTHFUNC_EQUAL )
		{
		}
		else
		{
		}
	}

	//
	// check blend bits
	//
	if ( diff & ( GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS ) )
	{
		GLenum srcFactor, dstFactor;

		if ( stateBits & ( GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS ) )
		{
			switch ( stateBits & GLS_SRCBLEND_BITS )
			{
			case GLS_SRCBLEND_ZERO:
				srcFactor = GL_ZERO;
				break;
			case GLS_SRCBLEND_ONE:
				srcFactor = GL_ONE;
				break;
			case GLS_SRCBLEND_DST_COLOR:
				srcFactor = GL_DST_COLOR;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
				srcFactor = GL_ONE_MINUS_DST_COLOR;
				break;
			case GLS_SRCBLEND_SRC_ALPHA:
				srcFactor = GL_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
				srcFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_DST_ALPHA:
				srcFactor = GL_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
				srcFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ALPHA_SATURATE:
				srcFactor = GL_SRC_ALPHA_SATURATE;
				break;
			default:
				srcFactor = GL_ONE;		// to get warning to shut up
				ri.Error( ERR_DROP, "GL_State: invalid src blend state bits\n" );
				break;
			}

			switch ( stateBits & GLS_DSTBLEND_BITS )
			{
			case GLS_DSTBLEND_ZERO:
				dstFactor = GL_ZERO;
				break;
			case GLS_DSTBLEND_ONE:
				dstFactor = GL_ONE;
				break;
			case GLS_DSTBLEND_SRC_COLOR:
				dstFactor = GL_SRC_COLOR;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
				dstFactor = GL_ONE_MINUS_SRC_COLOR;
				break;
			case GLS_DSTBLEND_SRC_ALPHA:
				dstFactor = GL_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
				dstFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_DST_ALPHA:
				dstFactor = GL_DST_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
				dstFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			default:
				dstFactor = GL_ONE;		// to get warning to shut up
				ri.Error( ERR_DROP, "GL_State: invalid dst blend state bits\n" );
				break;
			}

		}
		else
		{
		}
	}

	//
	// check depthmask
	//
	if ( diff & GLS_DEPTHMASK_TRUE )
	{
		if ( stateBits & GLS_DEPTHMASK_TRUE )
		{
		}
		else
		{
		}
	}

	//
	// fill/line mode
	//
	if ( diff & GLS_POLYMODE_LINE )
	{
		if ( stateBits & GLS_POLYMODE_LINE )
		{
		}
		else
		{
		}
	}

	//
	// depthtest
	//
	if ( diff & GLS_DEPTHTEST_DISABLE )
	{
		if ( stateBits & GLS_DEPTHTEST_DISABLE )
		{
		}
		else
		{
		}
	}

	if ((diff & GLS_MULTITEXTURE_ENV) || (diff & GLS_MULTITEXTURE))
	{
		if (stateBits & GLS_MULTITEXTURE_ENV)
		{
			GL_TexEnv(GL_COMBINE4_NV);
		}
		else if (stateBits & GLS_MULTITEXTURE)
		{
			if (glState.cntTexEnvExt != GLS_MULTITEXTURE)
			{
				glState.cntTexEnvExt = GLS_MULTITEXTURE;
			}

			GL_TexEnv(GL_COMBINE);
		}
		else
		{
			GL_TexEnv(GL_MODULATE);
		}
	}

	//
	// alpha test
	//
	if ( diff & GLS_ATEST_BITS )
	{
		qboolean a2c = ( r_ext_multisample && r_ext_multisample->integer > 1 && r_alphaToCoverage && r_alphaToCoverage->integer ) ? qtrue : qfalse;
		switch (stateBits & GLS_ATEST_BITS)
		{
		case 0:
			if ( r_ext_multisample && r_ext_multisample->integer > 1 ) {
			}
			break;
		case GLS_ATEST_GT_0:
			if ( a2c ) {
			}
			break;
		case GLS_ATEST_LT_80:
			if ( r_ext_multisample && r_ext_multisample->integer > 1 ) {
			}
			break;
		case GLS_ATEST_GE_80:
			if ( a2c ) {
			}
			break;
		case GLS_ATEST_LT_FOLIAGE1:
			break;
		case GLS_ATEST_GE_FOLIAGE1:
			break;
		case GLS_ATEST_LT_FOLIAGE2:
			break;
		case GLS_ATEST_GE_FOLIAGE2:
			break;
		default:
			assert(0);
			break;
		}
	}

	if (diff & GLS_CLAMP_EDGE)
	{
		float clampValue;

		if (haveClampToEdge)
		{
			if (stateBits & GLS_CLAMP_EDGE) {
				clampValue = GL_CLAMP_TO_EDGE;
			}
			else {
				clampValue = GL_REPEAT;
			}
		}
		else
		{
			if (stateBits & GLS_CLAMP_EDGE) {
				clampValue = GL_CLAMP;
			}
			else {
				clampValue = GL_REPEAT;
			}
		}

		if (0)
		{
			int currenttmu = glState.currenttmu;

			GL_SelectTexture(0);

			GL_SelectTexture(1);

			GL_SelectTexture(currenttmu);
		}
		else
		{
			GL_SelectTexture(0);
		}
	}
	
	if (diff & GLS_FOG)
	{
		if (glState.externalSetState & GLS_FOG)
		{

			if (stateBits & GLS_FOG_BLACK)
			{
				vec4_t fBlackFogColor = { 0, 0, 0, 1 };
			}
			else if (stateBits & GLS_FOG_WHITE)
			{
				vec4_t fWhiteFogColor = { 1, 1, 1, 1 };
			}
			else
			{
				//
				// Use the global fog
			}
		}
		else
		{
		}
	}
	else if (glState.externalSetState & GLS_FOG)
	{
		if (diff & GLS_FOG_ENABLED)
		{
			if (stateBits & GLS_FOG_ENABLED) {
			}
			else {
			}
		}

		if (diff & GLS_FOG_COLOR)
		{
			if (stateBits & GLS_FOG_BLACK)
			{
				vec4_t fBlackFogColor = { 0, 0, 0, 1 };
			}
			else if (stateBits & GLS_FOG_WHITE)
			{
				vec4_t fWhiteFogColor = { 1, 1, 1, 1 };
			}
			else
            {
                //
                // Use the global fog
            }
		}
	}

	glState.glStateBits = stateBits | glState.externalSetState;
}



/*
================
RB_Hyperspace

A player has predicted a teleport, but hasn't arrived yet
================
*/
static void RB_Hyperspace( void ) {
	float		c;

	if ( !backEnd.isHyperspace ) {
		// do initialization shit
	}

	c = ( backEnd.refdef.time & 255 ) / 255.0f;

	backEnd.isHyperspace = qtrue;
}


static void SetViewportAndScissor( void ) {
	VK_SetProjectionMatrix( backEnd.viewParms.vkProjectionMatrix );
	{
		vec3_t camRight;
		VectorNegate( backEnd.viewParms.ori.axis[1], camRight );
		VK_SetCameraBasis( backEnd.viewParms.ori.origin,
			backEnd.viewParms.ori.axis[0],
			camRight,
			backEnd.viewParms.ori.axis[2],
			tr.sunDirection,
			backEnd.refdef.floatTime );
	}
	VK_SetViewDepthBounds( r_znear->value, backEnd.viewParms.zFar );
	VK_Set3DViewport( backEnd.viewParms.viewportX, backEnd.viewParms.viewportY,
		backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight );
}

/*
=================
RB_BeginDrawingView

Any mirrored or portaled views have already been drawn, so prepare
to actually render the visible surfaces for this view
=================
*/
void RB_BeginDrawingView (void) {
	int clearBits = 0;

	// sync with gl if needed
	if ( r_finish->integer == 1 && !glState.finishCalled ) {
		glState.finishCalled = qtrue;
	}
	if ( r_finish->integer == 0 ) {
		glState.finishCalled = qtrue;
	}

	// we will need to change the projection matrix before drawing
	// 2D images again
	backEnd.in2D = qfalse;

	// ensures that depth writes are enabled for the depth clear
	GL_State( GLS_DEFAULT );
	VK_BeginFrame();

	//
	// set the modelview matrix for the viewer
	//
	SetViewportAndScissor();

	R_UploadDlights();

	if ( !backEnd.viewParms.farplane_distance || r_farplane_nofog->integer ) {
		VK_SetFog( qfalse, NULL, 0.0f, 0.0f );
	} else {
		float vFogColor[3];
		vFogColor[0] = backEnd.viewParms.farplane_color[0] * tr.identityLight;
		vFogColor[1] = backEnd.viewParms.farplane_color[1] * tr.identityLight;
		vFogColor[2] = backEnd.viewParms.farplane_color[2] * tr.identityLight;
		VK_SetFog( qtrue, vFogColor, backEnd.viewParms.farplane_bias, backEnd.viewParms.farplane_distance );
	}

	{
		qboolean clearColor = qfalse;
		float clearRgba[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
		if (!( backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
		{
			if ((backEnd.viewParms.farplane_distance && !tr.skyRendered && !tr.portalRendered) || tr.farclip)
			{
				clearColor = qtrue;
				clearRgba[0] = glState.fFogColor[0];
				clearRgba[1] = glState.fFogColor[1];
				clearRgba[2] = glState.fFogColor[2];
				clearRgba[3] = glState.fFogColor[3];
			}
			else if (r_fastsky->integer)
			{
				clearColor = qtrue;
				clearRgba[0] = 0.5f;
				clearRgba[1] = 0.5f;
				clearRgba[2] = 1.0f;
				clearRgba[3] = 1.0f;
			}
		}
		VK_ClearAttachments( clearColor, clearRgba, qtrue );
	}

	if ( ( backEnd.refdef.rdflags & RDF_HYPERSPACE ) )
	{
		RB_Hyperspace();
		return;
	}
	else
	{
		backEnd.isHyperspace = qfalse;
	}

	glState.faceCulling = -1;		// force face culling to set next time

	// we will only draw a sun if there was sky rendered in this view
	backEnd.skyRenderedThisView = qfalse;

	// clip to the plane of the portal
	if ( backEnd.viewParms.isPortal ) {
		float	plane[4];
		double	plane2[4];

		plane[0] = backEnd.viewParms.portalPlane.normal[0];
		plane[1] = backEnd.viewParms.portalPlane.normal[1];
		plane[2] = backEnd.viewParms.portalPlane.normal[2];
		plane[3] = backEnd.viewParms.portalPlane.dist;

		plane2[0] = DotProduct (backEnd.viewParms.ori.axis[0], plane);
		plane2[1] = DotProduct (backEnd.viewParms.ori.axis[1], plane);
		plane2[2] = DotProduct (backEnd.viewParms.ori.axis[2], plane);
		plane2[3] = DotProduct (plane, backEnd.viewParms.ori.origin) - plane[3];

		{
			float eyePlane[4] = {
				(float)-plane2[1],
				(float)plane2[2],
				(float)-plane2[0],
				(float)plane2[3]
			};
			VK_SetClipPlane( qtrue, eyePlane );
		}
	} else {
		VK_SetClipPlane( qfalse, NULL );
	}
}

/*
==================
RB_RenderDrawSurfList
==================
*/
static qboolean R_IsTranslucentOrSmokeSurf( const drawSurf_t *drawSurf ) {
	shader_t *shader;
	int entityNum, dlightMap;
	qboolean bStaticModel;
	unsigned int stageBits[MAX_SHADER_STAGES];
	int numStages = 0;
	int i;

	if ( *drawSurf->surface == SF_SPRITE ) {
		shader = tr.sortedShaders[((refSprite_t *)drawSurf->surface)->shaderNum];
	} else {
		R_DecomposeSort( drawSurf->sort, &entityNum, &shader, &dlightMap, &bStaticModel );
	}
	if ( !shader ) {
		return qfalse;
	}
	for ( i = 0; i < MAX_SHADER_STAGES && shader->unfoggedStages[i] && shader->unfoggedStages[i]->active; i++ ) {
		stageBits[numStages++] = shader->unfoggedStages[i]->stateBits;
	}
	return R_ClassifySurfaceTranslucent(
		*drawSurf->surface,
		(int)shader->sort,
		numStages,
		stageBits,
		SS_DECAL,
		SS_UNDERWATER,
		SS_BANNER,
		SF_SPRITE,
		SF_POLY,
		GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS,
		GLS_DEPTHMASK_TRUE ) ? qtrue : qfalse;
}

void RB_RenderDrawSurfList( drawSurf_t *drawSurfs, int numDrawSurfs ) {
	shader_t		*shader, *oldShader;
	int				entityNum, oldEntityNum;
	int				dlightMap, oldDlightMap;
	qboolean		depthRange, oldDepthRange;
	qboolean		bStaticModel, oldbStaticModel;
	int				i;
	drawSurf_t		*drawSurf;
	int				oldSort;
	float			originalTime;

	// save original time for entity shader offsets
	originalTime = backEnd.refdef.floatTime;

	// clear the z buffer, set the modelview, etc
	RB_BeginDrawingView ();

	// draw everything
	oldEntityNum = -1;
	backEnd.currentEntity = &tr.worldEntity;
	oldShader = NULL;
	oldDepthRange = qfalse;
	oldDlightMap = 0;
	oldSort = -1;
	oldbStaticModel = -1;
	depthRange = qfalse;

	backEnd.pc.c_surfaces += numDrawSurfs;
	backEnd.numSpheresUsed = 0;

	{
		qboolean splitAo = (!backEnd.viewParms.isPortal &&
			!(backEnd.refdef.rdflags & (RDF_NOWORLDMODEL | RDF_HUD)) &&
			VK_ShouldSplitPreTranslucentAo()) ? qtrue : qfalse;
		int passCount = splitAo ? 2 : 1;
		int passIdx;
		int opaqueCount = 0;
		int transCount = 0;

		for ( passIdx = 0; passIdx < passCount; passIdx++ ) {
			if ( splitAo && passIdx == 1 ) {
				if ( oldShader != NULL ) {
					RB_EndSurface();
					oldShader = NULL;
				}
				oldEntityNum = -1;
				oldDlightMap = 0;
				oldSort = -1;
				oldbStaticModel = -1;
				backEnd.isParticleSurface = qfalse;
				if ( depthRange ) {
					VK_SetDepthRange( 0.0f, 1.0f );
					depthRange = qfalse;
					oldDepthRange = qfalse;
					backEnd.isDepthHack = qfalse;
				}
				VK_RunPreTranslucentAoComposite();
			}

			for (i = 0, drawSurf = drawSurfs ; i < numDrawSurfs ; i++, drawSurf++) {
				if ( splitAo ) {
					qboolean isTrans = R_IsTranslucentOrSmokeSurf( drawSurf );
					if ( passIdx == 0 && isTrans ) {
						transCount++;
						continue;
					}
					if ( passIdx == 1 && !isTrans ) {
						continue;
					}
					if ( passIdx == 0 ) {
						opaqueCount++;
					}
				}
				qboolean isParticle = (*drawSurf->surface == SF_SPRITE || *drawSurf->surface == SF_POLY) ? qtrue : qfalse;
		if ( drawSurf->sort == (unsigned)oldSort && *drawSurf->surface != SF_SPRITE && isParticle == backEnd.isParticleSurface ) {
			// fast path, same as previous sort
			rb_surfaceTable[ *drawSurf->surface ]( drawSurf->surface );
			continue;
		}
		oldSort = (int)drawSurf->sort;
		if (*drawSurf->surface != SF_SPRITE) {
			R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &dlightMap, &bStaticModel);
		} else {
			shader = tr.sortedShaders[((refSprite_t*)drawSurf->surface)->shaderNum];
			entityNum = ENTITYNUM_WORLD;
			dlightMap = 0;
			bStaticModel = qfalse;
		}

		//
		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from seperate
		// entities merged into a single batch, like smoke and blood puff sprites
		if (shader != oldShader || dlightMap != oldDlightMap || (oldShader->flags & 1)
			|| ( entityNum != oldEntityNum && !shader->entityMergable )
			|| ( bStaticModel != oldbStaticModel && !shader->entityMergable )
			|| ( isParticle != backEnd.isParticleSurface )) {
			if (oldShader != NULL) {
				RB_EndSurface();
			}
			RB_BeginSurface( shader );
			oldShader = shader;
			oldDlightMap = dlightMap;
			backEnd.isParticleSurface = isParticle;
		}

		backEnd.currentSphere = &backEnd.spareSphere;
		//
		// change the modelview matrix if needed
		//
		if ( entityNum != oldEntityNum || bStaticModel != oldbStaticModel ) {
			depthRange = qfalse;

			if (bStaticModel) {
				backEnd.shaderStartTime = 0.0;
				backEnd.currentEntity = 0;
				backEnd.spareSphere.TessFunction = 0;
				backEnd.currentStaticModel = &backEnd.refdef.staticModels[entityNum];
				R_RotateForStaticModel(backEnd.currentStaticModel, &backEnd.viewParms, &backEnd.ori );
			}
			else {
				backEnd.currentStaticModel = NULL;
				if (entityNum != ENTITYNUM_WORLD) {
					backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
					backEnd.shaderStartTime = backEnd.currentEntity->e.shaderTime;

					// set up the transformation matrix
					R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.ori);

					// set up the dynamic lighting if needed
					if (backEnd.currentEntity->needDlights) {
						R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.ori);
					}

					if (backEnd.currentEntity->e.renderfx & RF_DEPTHHACK) {
						// hack the depth range to prevent view model from poking into walls
						depthRange = qtrue;
					}
					{
						qboolean skipSh = ((backEnd.currentEntity->e.renderfx & (RF_FIRST_PERSON | RF_DEPTHHACK)) != 0);
						vec3_t wLight = { 0.35f, 0.35f, 0.87f };
						if (backEnd.currentEntity->bLightGridCalculated) {
							wLight[0] = DotProduct(backEnd.currentEntity->lightDir, backEnd.currentEntity->e.axis[0]);
							wLight[1] = DotProduct(backEnd.currentEntity->lightDir, backEnd.currentEntity->e.axis[1]);
							wLight[2] = DotProduct(backEnd.currentEntity->lightDir, backEnd.currentEntity->e.axis[2]);
						}
						VK_SetShadowEntityInfo(
							entityNum, qtrue, skipSh,
							backEnd.currentEntity->e.origin,
							backEnd.currentEntity->e.axis,
							backEnd.currentEntity->e.radius > 1.0f ? backEnd.currentEntity->e.radius : 42.0f,
							wLight);
					}
				}
				else {
					backEnd.currentEntity = &tr.worldEntity;
					{
						float idAxis[3][3] = { {1,0,0}, {0,1,0}, {0,0,1} };
						float defLight[3] = { 0.35f, 0.35f, 0.87f };
						VK_SetShadowEntityInfo(-1, qfalse, qfalse, vec3_origin, idAxis, 0.0f, defLight);
					}
					backEnd.ori = backEnd.viewParms.world;
					backEnd.shaderStartTime = 0.0;
					R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.ori);
				}
			}

			VK_SetModelViewMatrix( backEnd.ori.modelMatrix );

			//
			// change depthrange if needed
			//
			if ( oldDepthRange != depthRange ) {
				if ( depthRange ) {
					VK_SetDepthRange( 0.7f, 1.0f );
					if ( r_sofiaViewmodelFov && r_sofiaViewmodelFov->value > 0.0f &&
					     !backEnd.viewParms.isPortal && !backEnd.viewParms.isPortalSky &&
					     backEnd.viewParms.viewportWidth > 0 && backEnd.viewParms.viewportHeight > 0 ) {
						float vmFov43 = r_sofiaViewmodelFov->value;
						float fovRatio;
						float fovX, fovY;
						float zNear, zFar, xmax, ymax;
						float vmProj[16];
						if ( vmFov43 < 50.0f ) vmFov43 = 50.0f;
						if ( vmFov43 > 115.0f ) vmFov43 = 115.0f;
						fovRatio = (float)backEnd.viewParms.viewportWidth / (float)backEnd.viewParms.viewportHeight * (3.0f / 4.0f);
						if ( fovRatio == 1.0f ) {
							fovX = vmFov43;
						} else {
							fovX = RAD2DEG( atanf( tanf( DEG2RAD( vmFov43 * 0.5f ) ) * fovRatio ) ) * 2.0f;
						}
						{
							float x = (float)backEnd.viewParms.viewportWidth / tanf( fovX / 360.0f * (float)M_PI );
							fovY = atan2f( (float)backEnd.viewParms.viewportHeight, x ) * 360.0f / (float)M_PI;
						}
						zNear = r_znear->value;
						zFar  = backEnd.viewParms.zFar;
						ymax  = zNear * tanf( fovY * (float)M_PI / 360.0f );
						xmax  = zNear * tanf( fovX * (float)M_PI / 360.0f );
						VK_BuildReversedZProjection( vmProj, -xmax, xmax, -ymax, ymax, zNear, zFar );
						VK_SetProjectionMatrix( vmProj );
					}
				} else {
					VK_SetDepthRange( 0.0f, 1.0f );
					VK_SetProjectionMatrix( backEnd.viewParms.vkProjectionMatrix );
				}
				oldDepthRange = depthRange;
				backEnd.isDepthHack = depthRange;
			}

			oldEntityNum = entityNum;
			oldbStaticModel = bStaticModel;
		}

		tess.dlightMap = dlightMap;
		if (r_fastdlights->integer) {
			tess.dlightMap = 0;
		}

		if (bStaticModel)
		{
			if (r_drawspherelights->integer) {
				RB_Static_BuildDLights();
			}

			if (!backEnd.currentStaticModel->bLightGridCalculated) {
				RB_Grid_SetupStaticModel();
			}
		}
		else if (backEnd.currentEntity->e.tiki)
		{
			if (shader->needsLGrid
				|| shader->needsLSpherical && r_fastentlight->integer
				|| !r_drawspherelights->integer)
			{
				backEnd.currentSphere->TessFunction = RB_CalcLightGridColor;
				RB_Grid_SetupEntity();
			}
			else if (shader->needsLSpherical)
			{
				if (tr.refdef.rdflags & RDF_HUD)
				{
					backEnd.currentSphere = &backEnd.hudSphere;
					backEnd.hudSphere.TessFunction = 0;
					RB_Sphere_SetupEntity();
				}
				else if (backEnd.currentEntity->sphereCalculated)
				{
					backEnd.currentSphere = &backEnd.spheres[backEnd.currentEntity->lightingSphere];
				}
				else
				{
					if (backEnd.numSpheresUsed == MAX_SPHERE_LIGHTS)
					{
						ri.Printf(PRINT_DEVELOPER, "Spherical lighting: Ran out of space in the sphere array!\n");
						backEnd.currentSphere = &backEnd.spareSphere;
					}
					else
					{
						backEnd.currentSphere = &backEnd.spheres[backEnd.numSpheresUsed];
						backEnd.currentEntity->lightingSphere = backEnd.numSpheresUsed++;
						backEnd.currentEntity->sphereCalculated = 1;
					}

					backEnd.currentSphere->TessFunction = NULL;
					RB_Sphere_SetupEntity();
				}
			}
		}

		if (*drawSurf->surface == SF_SPRITE) {
			backEnd.shaderStartTime = ((refSprite_t*)drawSurf->surface)->shaderTime;
		}

		// add the triangles for this surface
		rb_surfaceTable[ *drawSurf->surface ]( drawSurf->surface );
			}
		}
		if ( splitAo ) {
			VK_SofiaTonemap_SetSplitSurfCounts( opaqueCount, transCount );
		}
	}

	// draw the contents of the last shader batch
	if (oldShader != NULL) {
		RB_EndSurface();
	}
	backEnd.isParticleSurface = qfalse;
	backEnd.isDepthHack = qfalse;

	// go back to the world modelview matrix
	VK_SetModelViewMatrix( backEnd.viewParms.world.modelMatrix );
	if ( depthRange ) {
		VK_SetDepthRange( 0.0f, 1.0f );
	}

	RB_ShadowFinish();
	if (!(backEnd.refdef.rdflags & RDF_HUD)) {
		RB_RenderFlares();
		R_DrawLensFlares();
	}

	if (g_bInfoworldtris)
	{
		g_bInfoworldtris = 0;
		R_PrintInfoWorldtris();
	}

#if 0
	RB_DrawSun();
#endif
	// darken down any stencil shadows
	RB_ShadowFinish();		

	// add light flares on lights that aren't obscured
	RB_RenderFlares();
}

/*
==================
RB_RenderSpriteSurfList
==================
*/
void RB_RenderSpriteSurfList(drawSurf_t* drawSurfs, int numDrawSurfs) {
	shader_t	*shader;
	shader_t	*oldShader;
	qboolean	depthRange;
	qboolean	oldDepthRange;
	int			i;
	drawSurf_t	*drawSurf;

    backEnd.currentEntity = &tr.worldEntity;
    backEnd.currentStaticModel = 0;

	backEnd.pc.c_surfaces += numDrawSurfs;
	backEnd.ori = backEnd.viewParms.world;

	oldShader = NULL;
    depthRange = qfalse;
    oldDepthRange = qfalse;
    backEnd.isParticleSurface = qtrue;
    backEnd.isDepthHack = qfalse;

    for (i = 0, drawSurf = drawSurfs; i < numDrawSurfs; i++, drawSurf++) {
		shader = tr.sortedShaders[((refSprite_t*)drawSurf->surface)->shaderNum];
		depthRange = (((refSprite_t*)drawSurf->surface)->renderfx & RF_DEPTHHACK) != 0;

        if ((shader != oldShader || (oldShader->flags & RF_THIRD_PERSON) != 0) && !shader->entityMergable)
        {
			if (oldShader) {
				RB_EndSurface();
			}

            RB_BeginSurface(shader);
            oldShader = shader;
        }

        VK_SetModelViewMatrix( backEnd.ori.modelMatrix );

        if (oldDepthRange != depthRange)
        {
			if (depthRange) {
				VK_SetDepthRange( 0.7f, 1.0f );
			} else {
				VK_SetDepthRange( 0.0f, 1.0f );
			}

            oldDepthRange = depthRange;
            backEnd.isDepthHack = depthRange;
        }

        backEnd.shaderStartTime = ((refSprite_t*)drawSurf->surface)->shaderTime;

        // add the triangles for this surface
        rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
	}

	if (oldShader) {
		RB_EndSurface();
	}
	backEnd.isParticleSurface = qfalse;
	backEnd.isDepthHack = qfalse;

    // go back to the world modelview matrix
    VK_SetModelViewMatrix( backEnd.viewParms.world.modelMatrix );
	// go back to the previous depth range
	if (depthRange) {
		VK_SetDepthRange( 0.0f, 1.0f );
	}
}


/*
============================================================================

RENDER BACK END THREAD FUNCTIONS

============================================================================
*/

/*
================
RB_SetGL2D

================
*/
void	RB_SetGL2D (void) {
	Set2DWindow(0, 0, glConfig.vidWidth, glConfig.vidHeight, 0.0, glConfig.vidWidth, glConfig.vidHeight, 0.0, 0.0, 1.0);
}


/*
=============
RE_StretchRaw

FIXME: not exactly backend
Stretches a raw 32 bit power of 2 bitmap image over the given screen rectangle.
Used for cinematics.
=============
*/
void RE_StretchRaw (int x, int y, int w, int h, int cols, int rows, int components, const byte* data) {
	int i;
	byte *rgba;
	vkVertex2D_t verts[4];
	static const unsigned int indices[6] = { 0, 1, 2, 0, 2, 3 };

	if ( !tr.registered || !data || cols <= 0 || rows <= 0 ) {
		return;
	}
	R_IssuePendingRenderCommands();

	rgba = (byte *)ri.Hunk_AllocateTempMemory( cols * rows * 4 );
	if ( components == 3 ) {
		for ( i = 0; i < cols * rows; i++ ) {
			rgba[i * 4 + 0] = data[i * 3 + 0];
			rgba[i * 4 + 1] = data[i * 3 + 1];
			rgba[i * 4 + 2] = data[i * 3 + 2];
			rgba[i * 4 + 3] = 255;
		}
	} else {
		Com_Memcpy( rgba, data, cols * rows * 4 );
		for ( i = 0; i < cols * rows; i++ ) {
			rgba[i * 4 + 3] = 255;
		}
	}

	if ( cols == tr.scratchImage->width && rows == tr.scratchImage->height && tr.scratchImage->texnum ) {
		VK_UpdateTexture( tr.scratchImage->texnum, cols, rows, rgba );
	} else {
		if ( tr.scratchImage->texnum ) {
			VK_DestroyTexture( tr.scratchImage->texnum );
		}
		tr.scratchImage->width = tr.scratchImage->uploadWidth = cols;
		tr.scratchImage->height = tr.scratchImage->uploadHeight = rows;
		tr.scratchImage->texnum = VK_CreateTexture( cols, rows, rgba, qfalse, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE );
	}
	ri.Hunk_FreeTempMemory( rgba );

	RB_SetGL2D();

	verts[0].x = (float)x;     verts[0].y = (float)y;     verts[0].u = 0.5f / cols;               verts[0].v = 0.5f / rows;
	verts[1].x = (float)(x+w); verts[1].y = (float)y;     verts[1].u = ((float)cols - 0.5f) / cols; verts[1].v = 0.5f / rows;
	verts[2].x = (float)(x+w); verts[2].y = (float)(y+h); verts[2].u = ((float)cols - 0.5f) / cols; verts[2].v = ((float)rows - 0.5f) / rows;
	verts[3].x = (float)x;     verts[3].y = (float)(y+h); verts[3].u = 0.5f / cols;               verts[3].v = ((float)rows - 0.5f) / rows;
	for ( i = 0; i < 4; i++ ) {
		verts[i].r = (byte)(tr.identityLight * 255);
		verts[i].g = (byte)(tr.identityLight * 255);
		verts[i].b = (byte)(tr.identityLight * 255);
		verts[i].a = 255;
	}
	VK_Draw2D( tr.scratchImage->texnum, GLS_DEPTHTEST_DISABLE, verts, 4, indices, 6 );
}

void RE_UploadCinematic (int w, int h, int cols, int rows, const byte *data, int client, qboolean dirty) {
	int i;
	byte *rgba;
	(void)w;
	(void)h;
	if ( !data || cols <= 0 || rows <= 0 ) {
		return;
	}
	rgba = (byte *)ri.Hunk_AllocateTempMemory( cols * rows * 4 );
	Com_Memcpy( rgba, data, cols * rows * 4 );
	for ( i = 0; i < cols * rows; i++ ) {
		rgba[i * 4 + 3] = 255;
	}
	if ( cols != tr.scratchImage[client].width || rows != tr.scratchImage[client].height || !tr.scratchImage[client].texnum ) {
		if ( tr.scratchImage[client].texnum ) {
			VK_DestroyTexture( tr.scratchImage[client].texnum );
		}
		tr.scratchImage[client].width = tr.scratchImage[client].uploadWidth = cols;
		tr.scratchImage[client].height = tr.scratchImage[client].uploadHeight = rows;
		tr.scratchImage[client].texnum = VK_CreateTexture( cols, rows, rgba, qfalse, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE );
	} else if ( dirty ) {
		VK_UpdateTexture( tr.scratchImage[client].texnum, cols, rows, rgba );
	}
	ri.Hunk_FreeTempMemory( rgba );
}

/*
=============
RB_SetColor

=============
*/
const void	*RB_SetColor( const void *data ) {
	const setColorCommand_t	*cmd;

	cmd = (const setColorCommand_t *)data;

	backEnd.color2D[0] = cmd->color[0] * 255;
	backEnd.color2D[1] = cmd->color[1] * 255;
	backEnd.color2D[2] = cmd->color[2] * 255;
	backEnd.color2D[3] = cmd->color[3] * 255;

	return (const void *)(cmd + 1);
}

/*
=============
RB_StretchPic
=============
*/
const void *RB_StretchPic ( const void *data ) {
	const stretchPicCommand_t	*cmd;
	shader_t *shader;
	int		numVerts, numIndexes;

	cmd = (const stretchPicCommand_t *)data;

	if ( !backEnd.in2D ) {
		RB_SetGL2D();
	}

	shader = cmd->shader;
	if ( shader != tess.shader ) {
		if ( tess.numIndexes ) {
			RB_EndSurface();
		}
		backEnd.currentEntity = &backEnd.entity2D;
		RB_BeginSurface( shader );
	}

	RB_CHECKOVERFLOW( 4, 6 );
	numVerts = tess.numVertexes;
	numIndexes = tess.numIndexes;

	tess.numVertexes += 4;
	tess.numIndexes += 6;

	tess.indexes[ numIndexes ] = numVerts + 3;
	tess.indexes[ numIndexes + 1 ] = numVerts + 0;
	tess.indexes[ numIndexes + 2 ] = numVerts + 2;
	tess.indexes[ numIndexes + 3 ] = numVerts + 2;
	tess.indexes[ numIndexes + 4 ] = numVerts + 0;
	tess.indexes[ numIndexes + 5 ] = numVerts + 1;

	*(int *)tess.vertexColors[ numVerts ] =
		*(int *)tess.vertexColors[ numVerts + 1 ] =
		*(int *)tess.vertexColors[ numVerts + 2 ] =
		*(int *)tess.vertexColors[ numVerts + 3 ] = *(int *)backEnd.color2D;

	tess.xyz[ numVerts ][0] = cmd->x;
	tess.xyz[ numVerts ][1] = cmd->y;
	tess.xyz[ numVerts ][2] = 0;

	tess.texCoords[ numVerts ][0][0] = cmd->s1;
	tess.texCoords[ numVerts ][0][1] = cmd->t1;

	tess.xyz[ numVerts + 1 ][0] = cmd->x + cmd->w;
	tess.xyz[ numVerts + 1 ][1] = cmd->y;
	tess.xyz[ numVerts + 1 ][2] = 0;

	tess.texCoords[ numVerts + 1 ][0][0] = cmd->s2;
	tess.texCoords[ numVerts + 1 ][0][1] = cmd->t1;

	tess.xyz[ numVerts + 2 ][0] = cmd->x + cmd->w;
	tess.xyz[ numVerts + 2 ][1] = cmd->y + cmd->h;
	tess.xyz[ numVerts + 2 ][2] = 0;

	tess.texCoords[ numVerts + 2 ][0][0] = cmd->s2;
	tess.texCoords[ numVerts + 2 ][0][1] = cmd->t2;

	tess.xyz[ numVerts + 3 ][0] = cmd->x;
	tess.xyz[ numVerts + 3 ][1] = cmd->y + cmd->h;
	tess.xyz[ numVerts + 3 ][2] = 0;

	tess.texCoords[ numVerts + 3 ][0][0] = cmd->s1;
	tess.texCoords[ numVerts + 3 ][0][1] = cmd->t2;

	return (const void *)(cmd + 1);
}

/*
=============
RB_SetupFog
=============
*/
void RB_SetupFog() {
	if (!backEnd.viewParms.farplane_distance) {
		glState.externalSetState &= ~GLS_FOG;
	} else if (r_farplane_nofog->integer) {
		glState.externalSetState &= ~GLS_FOG;
	} else {
		vec4_t vFogColor;


        vFogColor[0] = backEnd.viewParms.farplane_color[0] * tr.identityLight;
        vFogColor[1] = backEnd.viewParms.farplane_color[1] * tr.identityLight;
        vFogColor[2] = backEnd.viewParms.farplane_color[2] * tr.identityLight;
        vFogColor[3] = 1.0;
        GL_SetFogColor(vFogColor);

		glState.externalSetState |= GLS_FOG;
	}
}

/*
=============
RB_DrawSurfs

=============
*/
const void	*RB_DrawSurfs( const void *data ) {
	const drawSurfsCommand_t	*cmd;

	// finish any 2D drawing if needed
	if ( tess.numIndexes ) {
		RB_EndSurface();
	}

	cmd = (const drawSurfsCommand_t *)data;

	backEnd.refdef = cmd->refdef;
	backEnd.viewParms = cmd->viewParms;

	RB_SetupFog();
	RB_RenderDrawSurfList( cmd->drawSurfs, cmd->numDrawSurfs );

	return (const void *)(cmd + 1);
}


/*
=============
RB_DrawSurfs

=============
*/
const void* RB_SpriteSurfs(const void* data) {
    const drawSurfsCommand_t* cmd;

    // finish any 2D drawing if needed
    if (tess.numIndexes) {
        RB_EndSurface();
    }

    cmd = (const drawSurfsCommand_t*)data;

    backEnd.refdef = cmd->refdef;
    backEnd.viewParms = cmd->viewParms;
	
	RB_SetupFog();
    RB_RenderSpriteSurfList(cmd->drawSurfs, cmd->numDrawSurfs);

    return (const void*)(cmd + 1);
}


/*
=============
RB_DrawBuffer

=============
*/
const void	*RB_DrawBuffer( const void *data ) {
	const drawBufferCommand_t	*cmd;

	cmd = (const drawBufferCommand_t *)data;
	VK_BeginFrame();

	return (const void *)(cmd + 1);
}

/*
===============
RB_ShowImages

Draw all the images to the screen, on top of whatever
was there.  This is used to test for texture thrashing.

Also called by RE_EndRegistration
===============
*/
void RB_ShowImages( qboolean quiet ) {
	int		i;
	image_t	*image;
	float	x, y, w, h;
	int		start, end;

	if ( !backEnd.in2D ) {
		RB_SetGL2D();
	}



	start = ri.Milliseconds();

	for ( i=0 ; i<tr.numImages ; i++ ) {
		image = &tr.images[i];

		w = glConfig.vidWidth / 20;
		h = glConfig.vidHeight / 15;
		x = i % 20 * w;
		y = i / 20 * h;

		// show in proportional size in mode 2
		if ( r_showImages->integer == 2 ) {
			w *= image->uploadWidth / 512.0f;
			h *= image->uploadHeight / 512.0f;
		}

		GL_Bind( image );
	}


	end = ri.Milliseconds();

    if (!quiet) {
        ri.Printf(PRINT_ALL, "%i msec to draw all images\n", end - start);
    }
}

/*
=============
RB_ColorMask

=============
*/
const void *RB_ColorMask(const void *data)
{
	const colorMaskCommand_t *cmd = data;
	
	
	return (const void *)(cmd + 1);
}

/*
=============
RB_ClearDepth

=============
*/
const void *RB_ClearDepth(const void *data)
{
	const clearDepthCommand_t *cmd = data;
	
	if(tess.numIndexes)
		RB_EndSurface();

	// texture swapping test
	if (r_showImages->integer)
		RB_ShowImages(qtrue);

	VK_ClearAttachments( qfalse, NULL, qtrue );
	
	return (const void *)(cmd + 1);
}


/*
=============
RB_SwapBuffers

=============
*/
const void	*RB_SwapBuffers( const void *data ) {
	const swapBuffersCommand_t	*cmd;

	// finish any 2D drawing if needed
	if ( tess.numIndexes ) {
		RB_EndSurface();
	}

	// texture swapping test
	if ( r_showImages->integer ) {
		RB_ShowImages(qfalse);
	}

	cmd = (const swapBuffersCommand_t *)data;

	// we measure overdraw by reading back the stencil buffer and
	// counting up the number of increments that have happened
	if ( r_measureOverdraw->integer ) {
		int i;
		long sum = 0;
		unsigned char *stencilReadback;

		stencilReadback = ri.Hunk_AllocateTempMemory( glConfig.vidWidth * glConfig.vidHeight );

		for ( i = 0; i < glConfig.vidWidth * glConfig.vidHeight; i++ ) {
			sum += stencilReadback[i];
		}

		backEnd.pc.c_overDraw += sum;
		ri.Hunk_FreeTempMemory( stencilReadback );
	}


	GLimp_LogComment( "***************** RB_SwapBuffers *****************\n\n\n" );

	VKimp_EndFrame();

	backEnd.in2D = qfalse;

	return (const void *)(cmd + 1);
}

/*
====================
RB_ExecuteRenderCommands

This function will be called synchronously if running without
smp extensions, or asynchronously by another thread.
====================
*/
void RB_ExecuteRenderCommands( const void *data ) {
	int		t1, t2;

	t1 = ri.Milliseconds ();

	while ( 1 ) {
		data = PADP(data, sizeof(void *));

		switch ( *(const int *)data ) {
		case RC_SET_COLOR:
			data = RB_SetColor( data );
			break;
		case RC_STRETCH_PIC:
			data = RB_StretchPic( data );
			break;
		case RC_DRAW_SURFS:
			data = RB_DrawSurfs( data );
			break;
		case RC_SPRITE_SURFS:
			data = RB_SpriteSurfs( data );
			break;
		case RC_DRAW_BUFFER:
			data = RB_DrawBuffer( data );
			break;
		case RC_SWAP_BUFFERS:
			data = RB_SwapBuffers( data );
			break;
		case RC_SCREENSHOT:
			data = RB_TakeScreenshotCmd( data );
			break;
		case RC_VIDEOFRAME:
			data = RB_TakeVideoFrameCmd( data );
			break;
		case RC_COLORMASK:
			data = RB_ColorMask(data);
			break;
		case RC_CLEARDEPTH:
			data = RB_ClearDepth(data);
			break;
		case RC_END_OF_LIST:
		default:
			// stop rendering
			t2 = ri.Milliseconds ();
			backEnd.pc.msec = t2 - t1;
			return;
		}
	}

}
