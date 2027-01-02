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
#include "../sofia/renderervk/vk_sofia_tonemap.h"


/*

  for a projection shadow:

  point[x] += light vector * ( z - shadow plane )
  point[y] +=
  point[z] = shadow plane

  1 0 light[x] / light[z]

*/

typedef struct {
	int		i2;
	int		facing;
} edgeDef_t;

#define	MAX_EDGE_DEFS	32

static	edgeDef_t	edgeDefs[SHADER_MAX_VERTEXES][MAX_EDGE_DEFS];
static	int			numEdgeDefs[SHADER_MAX_VERTEXES];
static	int			facing[SHADER_MAX_INDEXES/3];

void R_AddEdgeDef( int i1, int i2, int localFacing ) {
	int		c;

	c = numEdgeDefs[ i1 ];
	if ( c == MAX_EDGE_DEFS ) {
		return;		// overflow
	}
	edgeDefs[ i1 ][ c ].i2 = i2;
	edgeDefs[ i1 ][ c ].facing = localFacing;

	numEdgeDefs[ i1 ]++;
}

void R_RenderShadowEdges( int cullMode ) {
	int		i;
	vkVertex3D_t verts[SHADER_MAX_VERTEXES];
	unsigned int indices[SHADER_MAX_INDEXES];
	int		numVerts = 0, numIndices = 0;

#if 0
	int		numTris;

	// dumb way -- render every triangle's edges
	numTris = tess.numIndexes / 3;

	for ( i = 0 ; i < numTris ; i++ ) {
		int		i1, i2, i3;

		if ( !facing[i] ) {
			continue;
		}

		i1 = tess.indexes[ i*3 + 0 ];
		i2 = tess.indexes[ i*3 + 1 ];
		i3 = tess.indexes[ i*3 + 2 ];

		(void)i1; (void)i2; (void)i3;
	}
#else
	int		c, c2;
	int		j, k;
	int		i2;
	int		hit[2];

	// an edge is NOT a silhouette edge if its face doesn't face the light,
	// or if it has a reverse paired edge that also faces the light.
	// A well behaved polyhedron would have exactly two faces for each edge,
	// but lots of models have dangling edges or overfanned edges

	for ( i = 0 ; i < tess.numVertexes ; i++ ) {
		c = numEdgeDefs[ i ];
		for ( j = 0 ; j < c ; j++ ) {
			if ( !edgeDefs[ i ][ j ].facing ) {
				continue;
			}

			hit[0] = 0;
			hit[1] = 0;

			i2 = edgeDefs[ i ][ j ].i2;
			c2 = numEdgeDefs[ i2 ];
			for ( k = 0 ; k < c2 ; k++ ) {
				if ( edgeDefs[ i2 ][ k ].i2 == i ) {
					hit[ edgeDefs[ i2 ][ k ].facing ]++;
				}
			}

			// if it doesn't share the edge with another front facing
			// triangle, it is a sil edge
			if ( hit[ 1 ] == 0 ) {
				int idx[4] = { i, i + tess.numVertexes, i2, i2 + tess.numVertexes };
				int v;
				if ( numVerts + 4 > SHADER_MAX_VERTEXES || numIndices + 6 > SHADER_MAX_INDEXES ) {
					break;
				}
				for ( v = 0; v < 4; v++ ) {
					verts[numVerts + v].x = tess.xyz[idx[v]][0];
					verts[numVerts + v].y = tess.xyz[idx[v]][1];
					verts[numVerts + v].z = tess.xyz[idx[v]][2];
					verts[numVerts + v].u0 = 0.0f; verts[numVerts + v].v0 = 0.0f;
					verts[numVerts + v].u1 = 0.0f; verts[numVerts + v].v1 = 0.0f;
					verts[numVerts + v].r = 51; verts[numVerts + v].g = 51; verts[numVerts + v].b = 51; verts[numVerts + v].a = 255;
				}
				indices[numIndices++] = (unsigned int)(numVerts + 0);
				indices[numIndices++] = (unsigned int)(numVerts + 1);
				indices[numIndices++] = (unsigned int)(numVerts + 2);
				indices[numIndices++] = (unsigned int)(numVerts + 2);
				indices[numIndices++] = (unsigned int)(numVerts + 1);
				indices[numIndices++] = (unsigned int)(numVerts + 3);
				numVerts += 4;
			}
		}
	}
#endif
	if ( numIndices > 0 ) {
		VK_Draw3D( tr.whiteImage ? tr.whiteImage->texnum : 1, 0, 0,
		           GLS_COLOR_NOMASK, cullMode, qfalse,
		           verts, numVerts, indices, numIndices );
	}
}


/*
=================
RB_ShadowTessEnd

triangleFromEdge[ v1 ][ v2 ]


  set triangle from edge( v1, v2, tri )
  if ( facing[ triangleFromEdge[ v1 ][ v2 ] ] && !facing[ triangleFromEdge[ v2 ][ v1 ] ) {
  }
=================
*/
void RB_ShadowTessEnd( void ) {
	if ( VK_SofiaTonemap_ShouldSuppressBuiltInShadows() ) {
		return;
	}
	int		i;
	int		numTris;
	vec3_t	lightDir;

	// we can only do this if we have enough space in the vertex buffers
	if ( tess.numVertexes >= SHADER_MAX_VERTEXES / 2 ) {
		return;
	}

	if ( glConfig.stencilBits < 4 ) {
		return;
	}

	VectorCopy( backEnd.currentEntity->lightDir, lightDir );

	// project vertexes away from light direction
	for ( i = 0 ; i < tess.numVertexes ; i++ ) {
		VectorMA( tess.xyz[i], -512, lightDir, tess.xyz[i+tess.numVertexes] );
	}

	// decide which triangles face the light
	Com_Memset( numEdgeDefs, 0, 4 * tess.numVertexes );

	numTris = tess.numIndexes / 3;
	for ( i = 0 ; i < numTris ; i++ ) {
		int		i1, i2, i3;
		vec3_t	d1, d2, normal;
		float	*v1, *v2, *v3;
		float	d;

		i1 = tess.indexes[ i*3 + 0 ];
		i2 = tess.indexes[ i*3 + 1 ];
		i3 = tess.indexes[ i*3 + 2 ];

		v1 = tess.xyz[ i1 ];
		v2 = tess.xyz[ i2 ];
		v3 = tess.xyz[ i3 ];

		VectorSubtract( v2, v1, d1 );
		VectorSubtract( v3, v1, d2 );
		CrossProduct( d1, d2, normal );

		d = DotProduct( normal, lightDir );
		if ( d > 0 ) {
			facing[ i ] = 1;
		} else {
			facing[ i ] = 0;
		}

		// create the edges
		R_AddEdgeDef( i1, i2, facing[ i ] );
		R_AddEdgeDef( i2, i3, facing[ i ] );
		R_AddEdgeDef( i3, i1, facing[ i ] );
	}

	// draw the silhouette edges
	GL_Bind( tr.whiteImage );
	GL_State( GLS_COLOR_NOMASK );

	// mirrors have the culling order reversed
	if ( backEnd.viewParms.isMirror ) {
		VK_SetStencilMode( 1 );
		R_RenderShadowEdges( 1 );

		VK_SetStencilMode( 2 );
		R_RenderShadowEdges( 2 );
	} else {
		VK_SetStencilMode( 1 );
		R_RenderShadowEdges( 2 );

		VK_SetStencilMode( 2 );
		R_RenderShadowEdges( 1 );
	}

	VK_SetStencilMode( 0 );
}

/*
=================
RB_ComputeShadowVolume

=================
*/
void RB_ComputeShadowVolume() {
    int i;
    int numTris;
    vec3_t lightDir;

    if (r_shadows->integer != 3 || glConfig.stencilBits < 8) {
        return;
    }

    VectorSet(lightDir, -2.0, 1.5, 1.0);

    // project vertexes away from light direction
    for (i = 0; i < tess.numVertexes; i++) {
        VectorMA(tess.xyz[i], -512, lightDir, tess.xyz[i + tess.numVertexes]);
    }

    // decide which triangles face the light
    Com_Memset(numEdgeDefs, 0, 4 * tess.numVertexes);

    numTris = tess.numIndexes / 3;
    for (i = 0; i < numTris; i++) {
        int		i1, i2, i3;
        vec3_t	d1, d2, normal;
        float* v1, * v2, * v3;
        float	d;

        i1 = tess.indexes[i * 3 + 0];
        i2 = tess.indexes[i * 3 + 1];
        i3 = tess.indexes[i * 3 + 2];

        v1 = tess.xyz[i1];
        v2 = tess.xyz[i2];
        v3 = tess.xyz[i3];

        VectorSubtract(v2, v1, d1);
        VectorSubtract(v3, v1, d2);
        CrossProduct(d1, d2, normal);

        d = DotProduct(normal, lightDir);
        if (d > 0) {
            facing[i] = 1;
        } else {
            facing[i] = 0;
        }

        // create the edges
        R_AddEdgeDef(i1, i2, facing[i]);
        R_AddEdgeDef(i2, i3, facing[i]);
        R_AddEdgeDef(i3, i1, facing[i]);
    }

	// draw the silhouette edges
	GL_Bind( tr.whiteImage );
	GL_State( GLS_COLOR_NOMASK );

	// mirrors have the culling order reversed
	if ( backEnd.viewParms.isMirror ) {
		VK_SetStencilMode( 1 );
		R_RenderShadowEdges( 1 );

		VK_SetStencilMode( 2 );
		R_RenderShadowEdges( 2 );
	} else {
		VK_SetStencilMode( 1 );
		R_RenderShadowEdges( 2 );

		VK_SetStencilMode( 2 );
		R_RenderShadowEdges( 1 );
	}

	VK_SetStencilMode( 0 );
}

/*
=================
RB_ShadowFinish

Darken everything that is is a shadow volume.
We have to delay this until everything has been shadowed,
because otherwise shadows from different body parts would
overlap and double darken.
=================
*/
void RB_ShadowFinish( void ) {
	if ( VK_SofiaTonemap_ShouldSuppressBuiltInShadows() ) {
		return;
	}
	vkVertex3D_t verts[4];
	static const unsigned int indices[6] = { 0, 1, 2, 0, 2, 3 };
	static const float ident[16] = {
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		0, 0, 0, 1
	};
	int i;

	if ( r_shadows->integer != 2 ) {
		return;
	}
	if ( glConfig.stencilBits < 4 ) {
		return;
	}

	GL_Bind( tr.whiteImage );
	VK_SetModelViewMatrix( ident );
	VK_SetStencilMode( 3 );

	verts[0].x = -100.0f; verts[0].y =  100.0f; verts[0].z = -10.0f;
	verts[1].x =  100.0f; verts[1].y =  100.0f; verts[1].z = -10.0f;
	verts[2].x =  100.0f; verts[2].y = -100.0f; verts[2].z = -10.0f;
	verts[3].x = -100.0f; verts[3].y = -100.0f; verts[3].z = -10.0f;
	for ( i = 0; i < 4; i++ ) {
		verts[i].u0 = 0.0f; verts[i].v0 = 0.0f;
		verts[i].u1 = 0.0f; verts[i].v1 = 0.0f;
		verts[i].r = 153; verts[i].g = 153; verts[i].b = 153; verts[i].a = 255;
	}

	VK_Draw3D( tr.whiteImage ? tr.whiteImage->texnum : 1, 0, 0,
	           GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
	           0, qfalse, verts, 4, indices, 6 );

	VK_SetStencilMode( 0 );
	VK_SetModelViewMatrix( backEnd.ori.modelMatrix );
}
