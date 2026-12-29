#ifndef VK_GLCOMPAT_H
#define VK_GLCOMPAT_H

/* Plain integer enum constants used by MoHAA's shader/image metadata.
 * Zero OpenGL headers are included here. */
#define GL_REPEAT                     0x2901
#define GL_CLAMP                      0x2900
#define GL_CLAMP_TO_EDGE              0x812F

#define GL_RGBA                       0x1908
#define GL_RGB                        0x1907
#define GL_BGR                        0x80E0
#define GL_BGR_EXT                    0x80E0
#define GL_RGBA8                      0x8058
#define GL_RGB8                       0x8051
#define GL_RGB5                       0x8050
#define GL_RGBA4                      0x8056
#define GL_LUMINANCE8                 0x8040

#define GL_NEAREST                    0x2600
#define GL_LINEAR                     0x2601
#define GL_NEAREST_MIPMAP_NEAREST     0x2700
#define GL_LINEAR_MIPMAP_NEAREST      0x2701
#define GL_NEAREST_MIPMAP_LINEAR      0x2702
#define GL_LINEAR_MIPMAP_LINEAR       0x2703

#define GL_UNSIGNED_BYTE              0x1401
#define GL_TEXTURE_2D                 0x0DE1
typedef unsigned char GLboolean;
typedef unsigned int  GLenum;
typedef unsigned int  GLuint;
typedef int           GLint;
typedef int           GLsizei;
typedef float         GLfloat;
#ifndef APIENTRY
#define APIENTRY
#endif

#define GL_FALSE                      0
#define GL_TRUE                       1
#define GL_ZERO                       0
#define GL_ONE                        1
#define GL_SRC_COLOR                  0x0300
#define GL_ONE_MINUS_SRC_COLOR        0x0301
#define GL_SRC_ALPHA                  0x0302
#define GL_ONE_MINUS_SRC_ALPHA        0x0303
#define GL_DST_ALPHA                  0x0304
#define GL_ONE_MINUS_DST_ALPHA        0x0305
#define GL_DST_COLOR                  0x0306
#define GL_ONE_MINUS_DST_COLOR        0x0307
#define GL_SRC_ALPHA_SATURATE         0x0308
#define GL_COMBINE                    0x8570
#define GL_COMBINE4_NV                0x8503
#define GL_DEPTH_BUFFER_BIT           0x00000100
#define GL_STENCIL_BUFFER_BIT         0x00000400
#define GL_COLOR_BUFFER_BIT           0x00004000

#ifndef GLS_POLYGON_OFFSET
#define GLS_POLYGON_OFFSET            0x10000000u
#endif
#define GL_NO_ERROR                   0
#define GL_INVALID_ENUM               0x0500
#define GL_INVALID_VALUE              0x0501
#define GL_INVALID_OPERATION          0x0502
#define GL_STACK_OVERFLOW             0x0503
#define GL_STACK_UNDERFLOW            0x0504
#define GL_OUT_OF_MEMORY              0x0505
#define GL_ADD                        0x0104
#define GL_REPLACE                    0x1E01
#define GL_MODULATE                   0x2100
#define GL_DECAL                      0x2101

#define GL_FRONT                      0x0404
#define GL_BACK                       0x0405
#define GL_BACK_LEFT                  0x0402
#define GL_BACK_RIGHT                 0x0403

#define GL_RGB4_S3TC                  0x83A1
#define GL_COMPRESSED_RGB_S3TC_DXT1_EXT  0x83F0
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3

#endif /* VK_GLCOMPAT_H */
