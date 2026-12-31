// OpenGL, compatibility profile: its types, the numbers and the functions this client uses. The
// functions are pointers that OpenGl::load gets from the driver, as Windows itself only has those of
// OpenGL 1.1. Use this and not another OpenGL header; they can't be mixed.
//
// To use another function or number, add it here as it is in the OpenGL specification.
#ifndef RT4_PLATFORM_OPENGL_H
#define RT4_PLATFORM_OPENGL_H

#include <cstddef>
#include <cstdint>
#include <string>

typedef unsigned int GLenum;
typedef unsigned int GLbitfield;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef signed char GLbyte;
typedef unsigned char GLubyte;
typedef float GLfloat;
typedef double GLdouble;
typedef float GLclampf;
typedef double GLclampd;
typedef char GLchar;
typedef void GLvoid;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;

const GLboolean GL_FALSE = 0;
const GLboolean GL_TRUE = 1;
const GLenum GL_ACTIVE_TEXTURE = 0x84E0;
const GLenum GL_ADD = 0x0104;
const GLenum GL_ADD_SIGNED = 0x8574;
const GLenum GL_ALL_ATTRIB_BITS = 0xFFFFF;
const GLenum GL_ALPHA = 0x1906;
const GLenum GL_ALPHA_TEST = 0x0BC0;
const GLenum GL_ALPHA_TEST_FUNC = 0x0BC1;
const GLenum GL_ALWAYS = 0x0207;
const GLenum GL_AMBIENT = 0x1200;
const GLenum GL_AMBIENT_AND_DIFFUSE = 0x1602;
const GLenum GL_ARRAY_BUFFER = 0x8892;
const GLenum GL_ARRAY_BUFFER_BINDING = 0x8894;
const GLenum GL_BACK = 0x0405;
const GLenum GL_BACK_LEFT = 0x0402;
const GLenum GL_BGRA = 0x80E1;
const GLenum GL_BLEND = 0x0BE2;
const GLenum GL_BLEND_SRC = 0x0BE1;
const GLenum GL_C4UB_V3F = 0x2A23;
const GLenum GL_CLAMP_TO_EDGE = 0x812F;
const GLenum GL_CLIENT_PIXEL_STORE_BIT = 1;
const GLenum GL_CLIP_PLANE0 = 0x3000;
const GLenum GL_COLOR = 0x1800;
const GLenum GL_COLOR_ARRAY = 0x8076;
const GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0;
const GLenum GL_COLOR_BUFFER_BIT = 0x4000;
const GLenum GL_COLOR_LOGIC_OP = 0x0BF2;
const GLenum GL_COLOR_MATERIAL = 0x0B57;
const GLenum GL_COMBINE = 0x8570;
const GLenum GL_COMBINE_ALPHA = 0x8572;
const GLenum GL_COMBINE_RGB = 0x8571;
const GLenum GL_COMPILE = 0x1300;
const GLenum GL_COMPILE_STATUS = 0x8B81;
const GLenum GL_CONSTANT = 0x8576;
const GLenum GL_CONSTANT_ATTENUATION = 0x1207;
const GLenum GL_CULL_FACE = 0x0B44;
const GLenum GL_CURRENT_PROGRAM = 0x8B8D;
const GLenum GL_DEPTH_ATTACHMENT = 0x8D00;
const GLenum GL_DEPTH_BUFFER_BIT = 0x0100;
const GLenum GL_DEPTH_COMPONENT24 = 0x81A6;
const GLenum GL_DEPTH_TEST = 0x0B71;
const GLenum GL_DEPTH_WRITEMASK = 0x0B72;
const GLenum GL_DIFFUSE = 0x1201;
const GLenum GL_DRAW_BUFFER = 0x0C01;
const GLenum GL_DRAW_FRAMEBUFFER = 0x8CA9;
const GLenum GL_DRAW_FRAMEBUFFER_BINDING = 0x8CA6;
const GLenum GL_DST_COLOR = 0x0306;
const GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
const GLenum GL_ENABLE_BIT = 0x2000;
const GLenum GL_EYE_LINEAR = 0x2400;
const GLenum GL_EYE_PLANE = 0x2502;
const GLenum GL_FASTEST = 0x1101;
const GLenum GL_FILL = 0x1B02;
const GLenum GL_FLOAT = 0x1406;
const GLenum GL_FOG = 0x0B60;
const GLenum GL_FOG_BIT = 0x0080;
const GLenum GL_FOG_COLOR = 0x0B66;
const GLenum GL_FOG_DENSITY = 0x0B62;
const GLenum GL_FOG_END = 0x0B64;
const GLenum GL_FOG_HINT = 0x0C54;
const GLenum GL_FOG_MODE = 0x0B65;
const GLenum GL_FOG_START = 0x0B63;
const GLenum GL_FRAGMENT_PROGRAM_ARB = 0x8804;
const GLenum GL_FRAGMENT_SHADER = 0x8B30;
const GLenum GL_FRAMEBUFFER = 0x8D40;
const GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
const GLenum GL_FRONT = 0x0404;
const GLenum GL_FRONT_AND_BACK = 0x0408;
const GLenum GL_FRONT_LEFT = 0x0400;
const GLenum GL_GREATER = 0x0204;
const GLenum GL_INTERPOLATE = 0x8575;
const GLenum GL_LEQUAL = 0x0203;
const GLenum GL_LIGHT0 = 0x4000;
const GLenum GL_LIGHT1 = 0x4001;
const GLenum GL_LIGHTING = 0x0B50;
const GLenum GL_LIGHT_MODEL_AMBIENT = 0x0B53;
const GLenum GL_LINEAR = 0x2601;
const GLenum GL_LINEAR_ATTENUATION = 0x1208;
const GLenum GL_LINEAR_MIPMAP_LINEAR = 0x2703;
const GLenum GL_LINES = 1;
const GLenum GL_LINE_LOOP = 2;
const GLenum GL_LINK_STATUS = 0x8B82;
const GLenum GL_LUMINANCE_ALPHA = 0x190A;
const GLenum GL_LUMINANCE4_ALPHA4 = 0x8043;
const GLenum GL_MATRIX_MODE = 0x0BA0;
const GLenum GL_MAX_TEXTURE_COORDS = 0x8871;
const GLenum GL_MAX_TEXTURE_IMAGE_UNITS = 0x8872;
const GLenum GL_MAX_TEXTURE_UNITS = 0x84E2;
const GLenum GL_MODELVIEW = 0x1700;
const GLenum GL_MODULATE = 0x2100;
const GLenum GL_NEAREST = 0x2600;
const GLenum GL_NORMAL_ARRAY = 0x8075;
const GLenum GL_NORMAL_MAP = 0x8511;
const GLenum GL_NO_ERROR = 0;
const GLenum GL_OBJECT_LINEAR = 0x2401;
const GLenum GL_OBJECT_PLANE = 0x2501;
const GLenum GL_ONE = 1;
const GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
const GLenum GL_OPERAND0_RGB = 0x8590;
const GLenum GL_OPERAND1_RGB = 0x8591;
const GLenum GL_PACK_ALIGNMENT = 0x0D05;
const GLenum GL_PIXEL_UNPACK_BUFFER = 0x88EC;
const GLenum GL_PIXEL_UNPACK_BUFFER_BINDING = 0x88EF;
const GLenum GL_POINT_DISTANCE_ATTENUATION = 0x8129;
const GLenum GL_POINT_SIZE_MAX = 0x8127;
const GLenum GL_POINT_SIZE_MIN = 0x8126;
const GLenum GL_POLYGON_MODE = 0x0B40;
const GLenum GL_POLYGON_STIPPLE = 0x0B42;
const GLenum GL_POSITION = 0x1203;
const GLenum GL_PREVIOUS = 0x8578;
const GLenum GL_PRIMARY_COLOR = 0x8577;
const GLenum GL_PROGRAM_FORMAT_ASCII_ARB = 0x8875;
const GLenum GL_PROJECTION = 0x1701;
const GLenum GL_Q = 0x2003;
const GLenum GL_QUADRATIC_ATTENUATION = 0x1209;
const GLenum GL_QUADS = 7;
const GLenum GL_QUERY_RESULT = 0x8866;
const GLenum GL_QUERY_RESULT_AVAILABLE = 0x8867;
const GLenum GL_R = 0x2002;
const GLenum GL_R8 = 0x8229;
const GLenum GL_READ_BUFFER = 0x0C02;
const GLenum GL_READ_FRAMEBUFFER = 0x8CA8;
const GLenum GL_READ_FRAMEBUFFER_BINDING = 0x8CAA;
const GLenum GL_RED = 0x1903;
const GLenum GL_RENDERBUFFER = 0x8D41;
const GLenum GL_RENDERER = 0x1F01;
const GLenum GL_REPEAT = 0x2901;
const GLenum GL_REPLACE = 0x1E01;
const GLenum GL_RG = 0x8227;
const GLenum GL_RG8 = 0x822B;
const GLenum GL_RGB = 0x1907;
const GLenum GL_RGBA = 0x1908;
const GLenum GL_RGBA8 = 0x8058;
const GLenum GL_RGB_SCALE = 0x8573;
const GLenum GL_S = 0x2000;
const GLenum GL_SAMPLES_PASSED = 0x8914;
const GLenum GL_SCISSOR_BOX = 0x0C10;
const GLenum GL_SCISSOR_TEST = 0x0C11;
const GLenum GL_SMOOTH = 0x1D01;
const GLenum GL_SOURCE0_ALPHA = 0x8588;
const GLenum GL_SOURCE0_RGB = 0x8580;
const GLenum GL_SOURCE1_ALPHA = 0x8589;
const GLenum GL_SOURCE1_RGB = 0x8581;
const GLenum GL_SOURCE2_ALPHA = 0x858A;
const GLenum GL_SOURCE2_RGB = 0x8582;
const GLenum GL_SRC_ALPHA = 0x0302;
const GLenum GL_SRC_COLOR = 0x0300;
const GLenum GL_STATIC_DRAW = 0x88E4;
const GLenum GL_STENCIL_TEST = 0x0B90;
const GLenum GL_STREAM_DRAW = 0x88E0;
const GLenum GL_SUBTRACT = 0x84E7;
const GLenum GL_T = 0x2001;
const GLenum GL_T2F_V3F = 0x2A27;
const GLenum GL_TEXTURE = 0x1702;
const GLenum GL_TEXTURE0 = 0x84C0;
const GLenum GL_TEXTURE1 = 0x84C1;
const GLenum GL_TEXTURE2 = 0x84C2;
const GLenum GL_TEXTURE_1D = 0x0DE0;
const GLenum GL_TEXTURE_2D = 0x0DE1;
const GLenum GL_TEXTURE_3D = 0x806F;
const GLenum GL_TEXTURE_BASE_LEVEL = 0x813C;
const GLenum GL_TEXTURE_BINDING_2D = 0x8069;
const GLenum GL_TEXTURE_COORD_ARRAY = 0x8078;
const GLenum GL_TEXTURE_CUBE_MAP = 0x8513;
const GLenum GL_TEXTURE_CUBE_MAP_POSITIVE_X = 0x8515;
const GLenum GL_TEXTURE_ENV = 0x2300;
const GLenum GL_TEXTURE_ENV_COLOR = 0x2201;
const GLenum GL_TEXTURE_ENV_MODE = 0x2200;
const GLenum GL_TEXTURE_GEN_MODE = 0x2500;
const GLenum GL_TEXTURE_GEN_Q = 0x0C63;
const GLenum GL_TEXTURE_GEN_R = 0x0C62;
const GLenum GL_TEXTURE_GEN_S = 0x0C60;
const GLenum GL_TEXTURE_GEN_T = 0x0C61;
const GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
const GLenum GL_TEXTURE_MAX_LEVEL = 0x813D;
const GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
const GLenum GL_TEXTURE_WRAP_R = 0x8072;
const GLenum GL_TEXTURE_WRAP_S = 0x2802;
const GLenum GL_TEXTURE_WRAP_T = 0x2803;
const GLenum GL_TRIANGLES = 4;
const GLenum GL_TRIANGLE_FAN = 6;
const GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
const GLenum GL_UNPACK_ROW_LENGTH = 0x0CF2;
const GLenum GL_UNPACK_SKIP_PIXELS = 0x0CF4;
const GLenum GL_UNPACK_SKIP_ROWS = 0x0CF3;
const GLenum GL_UNPACK_SWAP_BYTES = 0x0CF0;
const GLenum GL_UNSIGNED_BYTE = 0x1401;
const GLenum GL_SHORT = 0x1402;
const GLenum GL_UNSIGNED_SHORT = 0x1403;
const GLenum GL_UNSIGNED_INT = 0x1405;
const GLenum GL_UNSIGNED_INT_8_8_8_8_REV = 0x8367;
const GLenum GL_VENDOR = 0x1F00;
const GLenum GL_VERSION = 0x1F02;
const GLenum GL_VERTEX_ARRAY = 0x8074;
const GLenum GL_VERTEX_ARRAY_BINDING = 0x85B5;
const GLenum GL_VERTEX_PROGRAM_ARB = 0x8620;
const GLenum GL_VERTEX_SHADER = 0x8B31;
const GLenum GL_VIEWPORT = 0x0BA2;
const GLenum GL_ZERO = 0;

// result, name, parameters
#ifndef GL_COPY_READ_BUFFER
#define GL_COPY_READ_BUFFER 0x8F36
#define GL_COPY_WRITE_BUFFER 0x8F37
#endif

#define RT4_GL_FUNCTIONS(X) \
    X(void, glActiveTexture, (GLenum texture)) \
    X(void, glAlphaFunc, (GLenum func, GLclampf ref)) \
    X(void, glAttachShader, (GLuint program, GLuint shader)) \
    X(void, glBegin, (GLenum mode)) \
    X(void, glBeginQuery, (GLenum target, GLuint query)) \
    X(void, glBindBuffer, (GLenum target, GLuint buffer)) \
    X(void, glBlitFramebuffer, (GLint fromX, GLint fromY, GLint fromX2, GLint fromY2, GLint toX, GLint toY, GLint toX2, GLint toY2, GLbitfield mask, GLenum filter)) \
    X(void, glBindFramebuffer, (GLenum target, GLuint framebuffer)) \
    X(void, glBindProgramARB, (GLenum target, GLuint program)) \
    X(void, glBindRenderbuffer, (GLenum target, GLuint renderbuffer)) \
    X(void, glBindTexture, (GLenum target, GLuint texture)) \
    X(void, glBindVertexArray, (GLuint array)) \
    X(void, glBlendFunc, (GLenum sfactor, GLenum dfactor)) \
    X(void, glBufferData, (GLenum target, GLsizeiptr size, const void* data, GLenum usage)) \
    X(void, glBufferSubData, (GLenum target, GLintptr offset, GLsizeiptr size, const void* data)) \
    X(void, glCallList, (GLuint list)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum target)) \
    X(void, glClear, (GLbitfield mask)) \
    X(void, glClearColor, (GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha)) \
    X(void, glClearDepth, (GLclampd depth)) \
    X(void, glClientActiveTexture, (GLenum texture)) \
    X(void, glColor3ub, (GLubyte red, GLubyte green, GLubyte blue)) \
    X(void, glColor4f, (GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha)) \
    X(void, glColor4fv, (const GLfloat* v)) \
    X(void, glColor4ub, (GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)) \
    X(void, glColorMask, (GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha)) \
    X(void, glColorMaterial, (GLenum face, GLenum mode)) \
    X(void, glColorPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid* ptr)) \
    X(void, glCompileShader, (GLuint shader)) \
    X(void, glCopyBufferSubData, (GLenum readTarget, GLenum writeTarget, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size)) \
    X(void, glCopyPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum type)) \
    X(void, glCopyTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height)) \
    X(GLuint, glCreateProgram, ()) \
    X(GLuint, glCreateShader, (GLenum type)) \
    X(void, glCullFace, (GLenum mode)) \
    X(void, glDeleteBuffers, (GLsizei n, const GLuint* buffers)) \
    X(void, glDeleteLists, (GLuint list, GLsizei range)) \
    X(void, glDeleteProgram, (GLuint program)) \
    X(void, glDeleteShader, (GLuint shader)) \
    X(void, glDeleteTextures, (GLsizei n, const GLuint* textures)) \
    X(void, glDepthFunc, (GLenum func)) \
    X(void, glDepthMask, (GLboolean flag)) \
    X(void, glDisable, (GLenum cap)) \
    X(void, glDisableClientState, (GLenum cap)) \
    X(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count)) \
    X(void, glDrawBuffer, (GLenum mode)) \
    X(void, glDrawElements, (GLenum mode, GLsizei count, GLenum type, const GLvoid* indices)) \
    X(void, glDrawElementsBaseVertex, (GLenum mode, GLsizei count, GLenum type, const GLvoid* indices, GLint baseVertex)) \
    X(void, glDrawPixels, (GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid* pixels)) \
    X(void, glEnable, (GLenum cap)) \
    X(void, glEnableClientState, (GLenum cap)) \
    X(void, glEnd, ()) \
    X(void, glEndList, ()) \
    X(void, glEndQuery, (GLenum target)) \
    X(void, glFinish, ()) \
    X(void, glFogf, (GLenum pname, GLfloat param)) \
    X(void, glFogfv, (GLenum pname, const GLfloat* params)) \
    X(void, glFogi, (GLenum pname, GLint param)) \
    X(void, glFramebufferRenderbuffer, (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)) \
    X(void, glFramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(void, glGenBuffers, (GLsizei n, GLuint* buffers)) \
    X(void, glGenFramebuffers, (GLsizei n, GLuint* framebuffers)) \
    X(GLuint, glGenLists, (GLsizei range)) \
    X(void, glGenProgramsARB, (GLsizei n, GLuint* programs)) \
    X(void, glGenQueries, (GLsizei n, GLuint* queries)) \
    X(void, glGenRenderbuffers, (GLsizei n, GLuint* renderbuffers)) \
    X(void, glGenTextures, (GLsizei n, GLuint* textures)) \
    X(void, glGenVertexArrays, (GLsizei n, GLuint* arrays)) \
    X(void, glGenerateMipmap, (GLenum target)) \
    X(GLenum, glGetError, ()) \
    X(void, glGetFloatv, (GLenum pname, GLfloat* params)) \
    X(void, glGetIntegerv, (GLenum pname, GLint* params)) \
    X(void, glGetProgramInfoLog, (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(void, glGetProgramiv, (GLuint program, GLenum pname, GLint* params)) \
    X(void, glGetQueryObjectuiv, (GLuint query, GLenum pname, GLuint* params)) \
    X(void, glGetShaderInfoLog, (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(void, glGetShaderiv, (GLuint shader, GLenum pname, GLint* params)) \
    X(const GLubyte*, glGetString, (GLenum name)) \
    X(void, glGetTexImage, (GLenum target, GLint level, GLenum format, GLenum type, GLvoid* pixels)) \
    X(void, glGetTexParameteriv, (GLenum target, GLenum pname, GLint* params)) \
    X(GLint, glGetUniformLocation, (GLuint program, const GLchar* name)) \
    X(void, glHint, (GLenum target, GLenum mode)) \
    X(void, glInterleavedArrays, (GLenum format, GLsizei stride, const GLvoid* pointer)) \
    X(GLboolean, glIsEnabled, (GLenum cap)) \
    X(void, glLightModelfv, (GLenum pname, const GLfloat* params)) \
    X(void, glLightf, (GLenum light, GLenum pname, GLfloat param)) \
    X(void, glLightfv, (GLenum light, GLenum pname, const GLfloat* params)) \
    X(void, glLineWidth, (GLfloat width)) \
    X(void, glLinkProgram, (GLuint program)) \
    X(void, glLoadIdentity, ()) \
    X(void, glLoadMatrixf, (const GLfloat* m)) \
    X(void, glMatrixMode, (GLenum mode)) \
    X(void, glMultiTexCoord2f, (GLenum target, GLfloat s, GLfloat t)) \
    X(void, glNewList, (GLuint list, GLenum mode)) \
    X(void, glNormalPointer, (GLenum type, GLsizei stride, const GLvoid* ptr)) \
    X(void, glOrtho, (GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble near_val, GLdouble far_val)) \
    X(void, glPixelStorei, (GLenum pname, GLint param)) \
    X(void, glPixelZoom, (GLfloat xfactor, GLfloat yfactor)) \
    X(void, glPointParameterf, (GLenum pname, GLfloat param)) \
    X(void, glPointParameterfv, (GLenum pname, const GLfloat* params)) \
    X(void, glPolygonMode, (GLenum face, GLenum mode)) \
    X(void, glPopAttrib, ()) \
    X(void, glPopClientAttrib, ()) \
    X(void, glPopMatrix, ()) \
    X(void, glProgramLocalParameter4fARB, (GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w)) \
    X(void, glProgramLocalParameter4fvARB, (GLenum target, GLuint index, const GLfloat* params)) \
    X(void, glProgramStringARB, (GLenum target, GLenum format, GLsizei len, const void* string)) \
    X(void, glPushAttrib, (GLbitfield mask)) \
    X(void, glPushClientAttrib, (GLbitfield mask)) \
    X(void, glPushMatrix, ()) \
    X(void, glRasterPos2i, (GLint x, GLint y)) \
    X(void, glReadBuffer, (GLenum mode)) \
    X(void, glReadPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid* pixels)) \
    X(void, glRenderbufferStorage, (GLenum target, GLenum internalformat, GLsizei width, GLsizei height)) \
    X(void, glRotatef, (GLfloat angle, GLfloat x, GLfloat y, GLfloat z)) \
    X(void, glScalef, (GLfloat x, GLfloat y, GLfloat z)) \
    X(void, glScissor, (GLint x, GLint y, GLsizei width, GLsizei height)) \
    X(void, glShadeModel, (GLenum mode)) \
    X(void, glShaderSource, (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)) \
    X(void, glTexCoord2f, (GLfloat s, GLfloat t)) \
    X(void, glTexCoordPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid* ptr)) \
    X(void, glTexEnvf, (GLenum target, GLenum pname, GLfloat param)) \
    X(void, glTexEnvfv, (GLenum target, GLenum pname, const GLfloat* params)) \
    X(void, glTexEnvi, (GLenum target, GLenum pname, GLint param)) \
    X(void, glTexGenfv, (GLenum coord, GLenum pname, const GLfloat* params)) \
    X(void, glTexGeni, (GLenum coord, GLenum pname, GLint param)) \
    X(void, glTexImage1D, (GLenum target, GLint level, GLint internalFormat, GLsizei width, GLint border, GLenum format, GLenum type, const GLvoid* pixels)) \
    X(void, glTexImage2D, (GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid* pixels)) \
    X(void, glTexImage3D, (GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const GLvoid* pixels)) \
    X(void, glTexParameteri, (GLenum target, GLenum pname, GLint param)) \
    X(void, glTexStorage2D, (GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height)) \
    X(void, glTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid* pixels)) \
    X(void, glTranslatef, (GLfloat x, GLfloat y, GLfloat z)) \
    X(void, glUniform1i, (GLint location, GLint v0)) \
    X(void, glUniform4f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void, glUniform4i, (GLint location, GLint v0, GLint v1, GLint v2, GLint v3)) \
    X(void, glUseProgram, (GLuint program)) \
    X(void, glVertex2f, (GLfloat x, GLfloat y)) \
    X(void, glVertex3f, (GLfloat x, GLfloat y, GLfloat z)) \
    X(void, glVertexPointer, (GLint size, GLenum type, GLsizei stride, const GLvoid* ptr)) \
    X(void, glViewport, (GLint x, GLint y, GLsizei width, GLsizei height))

#ifdef _WIN32
#define RT4_GL_API __stdcall
#else
#define RT4_GL_API
#endif

#define RT4_GL_DECLARE(result, name, parameters) extern result(RT4_GL_API* name) parameters;
RT4_GL_FUNCTIONS(RT4_GL_DECLARE)
#undef RT4_GL_DECLARE

namespace platform {

class OpenGl {
public:
    // Gets the functions of the context that is current now; all are used from its thread. Calling
    // one that the driver doesn't have throws.
    static void load();
    static void unload();  // before the context goes
    static bool isLoaded();
    // Counts up at each load: whatever was made in an earlier context is gone.
    static int contextNumber();

    static int version();  // major * 10 + minor, 0 if it can't be told
    static std::string describe(GLenum name);  // glGetString
    static bool hasExtension(const char* name);
    static void setSwapInterval(int interval);

    // One name for glBindTexture, glBindBuffer
    static int newTexture();
    static int newBuffer();
    static void deleteTexture(int name);
    static void deleteBuffer(int name);

    // What glVertexPointer and the like take while a buffer is bound: a place in that buffer
    static const void* at(intptr_t offset) { return reinterpret_cast<const void*>(offset); }
};

} // namespace platform

#endif
