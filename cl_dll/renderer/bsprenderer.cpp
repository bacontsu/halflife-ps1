/*
Trinity Rendering Engine - Copyright Andrew Lucas 2009-2012

The Trinity Engine is free software, distributed in the hope th-
at it will be useful, but WITHOUT ANY WARRANTY; without even the
implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the GNU Lesser General Public License for more det-
ails.

BSP Renderer
Original code by Buzer and Id Software
Extended and/or recoded by Andrew Lucas
*/

#if defined(_WIN32)
#include "windows.h"
#include <GL/glu.h>
#endif
#include "hud.h"
#include "cl_util.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include "stb_image.h"

#include "const.h"
#include "studio.h"
#include "entity_state.h"
#include "triangleapi.h"
#include "event_api.h"
#include "pm_defs.h"
#include "pm_movevars.h"

#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <math.h>
#include <fstream>
#include <iostream>

#include "propmanager.h"
#include "bsprenderer.h"
#include "particle_engine.h"
#include "watershader.h"
#include "mirrormanager.h"

#include "r_efx.h"
#include "r_studioint.h"
#include "studio_util.h"

#include "StudioModelRenderer.h"
#include "GameStudioModelRenderer.h"
extern CGameStudioModelRenderer g_StudioRenderer;

extern "C" 
{
#include "pm_shared.h"
}

float turbsin[] = {
	0, 0.19633, 0.392541, 0.588517, 0.784137, 0.979285, 1.17384, 1.3677,
	1.56072, 1.75281, 1.94384, 2.1337, 2.32228, 2.50945, 2.69512, 2.87916,
	3.06147, 3.24193, 3.42044, 3.59689, 3.77117, 3.94319, 4.11282, 4.27998,
	4.44456, 4.60647, 4.76559, 4.92185, 5.07515, 5.22538, 5.37247, 5.51632,
	5.65685, 5.79398, 5.92761, 6.05767, 6.18408, 6.30677, 6.42566, 6.54068,
	6.65176, 6.75883, 6.86183, 6.9607, 7.05537, 7.14579, 7.23191, 7.31368,
	7.39104, 7.46394, 7.53235, 7.59623, 7.65552, 7.71021, 7.76025, 7.80562,
	7.84628, 7.88222, 7.91341, 7.93984, 7.96148, 7.97832, 7.99036, 7.99759,
	8, 7.99759, 7.99036, 7.97832, 7.96148, 7.93984, 7.91341, 7.88222,
	7.84628, 7.80562, 7.76025, 7.71021, 7.65552, 7.59623, 7.53235, 7.46394,
	7.39104, 7.31368, 7.23191, 7.14579, 7.05537, 6.9607, 6.86183, 6.75883,
	6.65176, 6.54068, 6.42566, 6.30677, 6.18408, 6.05767, 5.92761, 5.79398,
	5.65685, 5.51632, 5.37247, 5.22538, 5.07515, 4.92185, 4.76559, 4.60647,
	4.44456, 4.27998, 4.11282, 3.94319, 3.77117, 3.59689, 3.42044, 3.24193,
	3.06147, 2.87916, 2.69512, 2.50945, 2.32228, 2.1337, 1.94384, 1.75281,
	1.56072, 1.3677, 1.17384, 0.979285, 0.784137, 0.588517, 0.392541, 0.19633,
	9.79717e-16, -0.19633, -0.392541, -0.588517, -0.784137, -0.979285, -1.17384, -1.3677,
	-1.56072, -1.75281, -1.94384, -2.1337, -2.32228, -2.50945, -2.69512, -2.87916,
	-3.06147, -3.24193, -3.42044, -3.59689, -3.77117, -3.94319, -4.11282, -4.27998,
	-4.44456, -4.60647, -4.76559, -4.92185, -5.07515, -5.22538, -5.37247, -5.51632,
	-5.65685, -5.79398, -5.92761, -6.05767, -6.18408, -6.30677, -6.42566, -6.54068,
	-6.65176, -6.75883, -6.86183, -6.9607, -7.05537, -7.14579, -7.23191, -7.31368,
	-7.39104, -7.46394, -7.53235, -7.59623, -7.65552, -7.71021, -7.76025, -7.80562,
	-7.84628, -7.88222, -7.91341, -7.93984, -7.96148, -7.97832, -7.99036, -7.99759,
	-8, -7.99759, -7.99036, -7.97832, -7.96148, -7.93984, -7.91341, -7.88222,
	-7.84628, -7.80562, -7.76025, -7.71021, -7.65552, -7.59623, -7.53235, -7.46394,
	-7.39104, -7.31368, -7.23191, -7.14579, -7.05537, -6.9607, -6.86183, -6.75883,
	-6.65176, -6.54068, -6.42566, -6.30677, -6.18408, -6.05767, -5.92761, -5.79398,
	-5.65685, -5.51632, -5.37247, -5.22538, -5.07515, -4.92185, -4.76559, -4.60647,
	-4.44456, -4.27998, -4.11282, -3.94319, -3.77117, -3.59689, -3.42044, -3.24193,
	-3.06147, -2.87916, -2.69512, -2.50945, -2.32228, -2.1337, -1.94384, -1.75281,
	-1.56072, -1.3677, -1.17384, -0.979285, -0.784137, -0.588517, -0.392541, -0.19633};

//===========================================
//	GLSL SHADERS
//===========================================

// Fog blend pass over the multitexture world geometry.
// The vertex stage stays fixed function, so gl_FogFragCoord carries either the radial fog coordinate array or the fragment depth.
char fog_fp[] =
	"#version 120\n"
	"void main()\n"
	"{\n"
	"	float fog = clamp((gl_Fog.end - abs(gl_FogFragCoord)) * gl_Fog.scale, 0.0, 1.0);\n"
	"	gl_FragColor = vec4(gl_Fog.color.rgb, 1.0 - fog);\n"
	"}\n";

// Fades fogged decals towards mid-gray.
// Invisible with the GL_DST_COLOR/GL_SRC_COLOR blend mode used for decals.
char decal_fp[] =
	"#version 120\n"
	"uniform sampler2D texture0;\n"
	"void main()\n"
	"{\n"
	"	vec4 color = texture2D(texture0, gl_TexCoord[0].xy);\n"
	"	float fog = clamp((gl_Fog.end - abs(gl_FogFragCoord)) * gl_Fog.scale, 0.0, 1.0);\n"
	"	gl_FragColor = vec4(vec3(0.498) * (1.0 - fog) + color.rgb * fog, color.a);\n"
	"}\n";

// Projective spotlight with a 3x3 PCF shadow map.
// Texture coordinates come from fixed function eye-linear texgen.
// One shadow map texel is 1/DEPTHMAP_RESOLUTION in the projected coordinate space,
// shadowsize scales the filter radius in texels.
char shadow_fp[] =
	"#version 120\n"
	"uniform sampler2D spotlighttex;\n"
	"uniform sampler1D attenuationtex;\n"
	"uniform sampler2DShadow shadowmap;\n"
	"uniform float shadowsize;\n"
	"void main()\n"
	"{\n"
	"	vec3 coord = gl_TexCoord[2].xyz / gl_TexCoord[2].w;\n"
	"	float flStep = shadowsize / 512.0;\n"
	"	float shadow = 0.0;\n"
	"	for (int y = -1; y <= 1; y++)\n"
	"	{\n"
	"		for (int x = -1; x <= 1; x++)\n"
	"			shadow += shadow2D(shadowmap, coord + vec3(flStep * float(x), flStep * float(y), 0.0)).r;\n"
	"	}\n"
	"	shadow /= 9.0;\n"
	"	vec4 color = texture2DProj(spotlighttex, gl_TexCoord[0]) * shadow;\n"
	"	color *= texture1DProj(attenuationtex, gl_TexCoord[1]);\n"
	"	gl_FragColor = vec4(gl_Color.rgb * color.rgb, 1.0);\n"
	"}\n";

// Point lights sample their 3D attenuation texture with eye linear texgen, so the
// texture coordinate directly encodes the fragment position relative to the light:
// (coord - 0.5) * radius * 2 is the world space offset from the light origin.
// That offset is also the lookup direction into the cube shadow map, which means the
// vertex stage can stay fixed function.
// The shadow map renders use an infinite far plane (same projection as the spot lights),
// so a stored depth of d maps back to a distance of 1 / (1 - d).
char pointshadow_fp[] =
	"#version 120\n"
	"uniform sampler3D attenuationtex;\n"
	"uniform samplerCube shadowcube;\n"
	"uniform float lightradius;\n"
	"uniform float shadowbias;\n"
	"uniform float shadowfilter;\n"
	"uniform float shadowsoftness;\n"
	"uniform float shadowres;\n"
	"float SampleShadow(vec3 rel)\n"
	"{\n"
	"	float axis = max(max(abs(rel.x), abs(rel.y)), abs(rel.z));\n"
	"	float dist = axis * lightradius * 2.0;\n"
	"	float depth = textureCube(shadowcube, rel).r;\n"
	"	float occluder = 1.0 / max(1.0 - depth, 0.000001);\n"
	"	return (dist - shadowbias <= occluder) ? 1.0 : 0.0;\n"
	"}\n"
	// Face tangent basis, so the filter kernel can be offset in cube map texel space
	// instead of screen space. Matches the cube map face layout from the spec.
	"void FaceAxes(vec3 rel, out vec3 axisU, out vec3 axisV)\n"
	"{\n"
	"	vec3 a = abs(rel);\n"
	"	if (a.x >= a.y && a.x >= a.z)\n"
	"	{\n"
	"		axisU = vec3(0.0, 0.0, rel.x > 0.0 ? -1.0 : 1.0);\n"
	"		axisV = vec3(0.0, -1.0, 0.0);\n"
	"	}\n"
	"	else if (a.y >= a.z)\n"
	"	{\n"
	"		axisU = vec3(1.0, 0.0, 0.0);\n"
	"		axisV = vec3(0.0, 0.0, rel.y > 0.0 ? 1.0 : -1.0);\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		axisU = vec3(rel.z > 0.0 ? 1.0 : -1.0, 0.0, 0.0);\n"
	"		axisV = vec3(0.0, -1.0, 0.0);\n"
	"	}\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec3 coord = gl_TexCoord[0].xyz;\n"
	"	vec3 rel = coord - 0.5;\n"
	"	float shadow;\n"
	"	if (shadowfilter > 0.5)\n"
	"	{\n"
	"		vec3 axisU, axisV;\n"
	"		FaceAxes(rel, axisU, axisV);\n"
	"		float axis = max(max(abs(rel.x), abs(rel.y)), abs(rel.z));\n"
	"		float flStep = axis * (2.0 / shadowres) * shadowsoftness;\n"
	"		vec3 stepU = axisU * flStep;\n"
	"		vec3 stepV = axisV * flStep;\n"
	"		shadow = 0.0;\n"
	"		for (int y = -1; y <= 1; y++)\n"
	"		{\n"
	"			for (int x = -1; x <= 1; x++)\n"
	"				shadow += SampleShadow(rel + stepU * float(x) + stepV * float(y));\n"
	"		}\n"
	"		shadow /= 9.0;\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		shadow = SampleShadow(rel);\n"
	"	}\n"
	"	vec3 atten = texture3D(attenuationtex, coord).rgb;\n"
	"	gl_FragColor = vec4(gl_Color.rgb * atten * shadow, 1.0);\n"
	"}\n";

// unit 0: 3D attenuation texture, texgen S/T/R holds (worldpos - lightpos) / (2 * radius) + 0.5
// unit 1: gloss map, its texture coordinates carry the diffuse UV
// unit 2: cube shadow map
// unit 3: normal map, its texture coordinates carry the world space vertex normal
// First world pass with bump mapping. Drawn instead of the fixed function multitexture
// base pass, so the normal map is applied before any dynamic light is added.
//
// The baked lightmap is the attenuation: how much bump is visible on a face depends on how
// much baked light landed there. The stored light array only supplies the direction, so a
// face does not have to be inside a dynamic light volume to be bump mapped.
//
// unit 0: lightmap atlas          gl_TexCoord[0].xy = lightmap UV
// unit 1: diffuse texture         gl_TexCoord[1].xy = texture UV
// unit 2: normal map              gl_TexCoord[2].xyz = world position (texgen, identity)
// unit 3: unused sampler          gl_TexCoord[3].xyz = world space vertex normal
char worldbump_fp[] =
	"#version 120\n"
	"uniform sampler2D lightmap;\n"
	"uniform sampler2D diffusemap;\n"
	"uniform sampler2D normalmap;\n"
	"uniform vec4 lightdata[4];\n"
	"uniform float lightcount;\n"
	"uniform float bumpstrength;\n"
	"uniform vec3 sundir;\n"
	"uniform float skystrength;\n"
	"void main()\n"
	"{\n"
	"\tvec2 uv = gl_TexCoord[1].xy;\n"
	"\tvec3 wp = gl_TexCoord[2].xyz;\n"
	"\tvec3 N = normalize(gl_TexCoord[3].xyz);\n"
	"\tvec3 nmap = texture2D(normalmap, uv).xyz;\n"
	"\tif (dot(nmap, nmap) > 0.01)\n"
	"\t{\n"
	"\t\tvec3 wp2 = wp * 64.0;\n"
	"\t\tvec3 dp2perp = cross(dFdy(wp2), N);\n"
	"\t\tvec3 dp1perp = cross(N, dFdx(wp2));\n"
	"\t\tvec2 duv1 = dFdx(uv);\n"
	"\t\tvec2 duv2 = dFdy(uv);\n"
	"\t\tvec3 T = dp2perp * duv1.x + dp1perp * duv2.x;\n"
	"\t\tvec3 B = dp2perp * duv1.y + dp1perp * duv2.y;\n"
	"\t\tfloat flMax = max(dot(T, T), dot(B, B));\n"
	"\t\tif (flMax > 1.0e-12)\n"
	"\t\t{\n"
	"\t\t\tfloat invmax = inversesqrt(flMax);\n"
	"\t\t\tN = normalize(mat3(T * invmax, B * invmax, N) * (nmap * 2.0 - 1.0));\n"
	"\t\t}\n"
	"\t}\n"
	"\tfloat flShade = 0.0;\n"
	"\tfloat flWeight = 0.0;\n"
	"\tfor (int i = 0; i < 4; i++)\n"
	"\t{\n"
	"\t\tif (float(i) >= lightcount)\n"
	"\t\t\tbreak;\n"
	"\t\t// Direction only: the baked lightmap decides how much light is here, the\n"
	"\t\t// distance falloff belongs to the dynamic light pass and would double count.\n"
	"\t\tvec3 rel = normalize(lightdata[i].xyz - wp);\n"
	"\t\tflShade += clamp(dot(N, rel) * 0.5 + 0.5, 0.0, 1.0);\n"
	"\t\tflWeight += 1.0;\n"
	"\t}\n"
	"\tflShade = (flWeight > 0.0) ? (flShade / flWeight) : 0.5;\n"
	"\tvec4 base = texture2D(diffusemap, uv);\n"
	"\t// The fixed function path ended up at 2 x lightmap x texture (REPLACE lightmap,\n"
	"\t// then DST_COLOR/SRC_COLOR texture multiply), so match that scale here or the\n"
	"\t// whole world, dynamic lights included, comes out too dark.\n"
	"\tvec3 lm = texture2D(lightmap, gl_TexCoord[0].xy).rgb * 2.0;\n"
	"\tfloat flLit = max(lm.r, max(lm.g, lm.b));\n"
	"\t// Not weighted by the lightmap texel: close up those texels are huge blocks and\n"
	"\t// the relief splits along them. The sky term below covers the dark faces.\n"
	"\tfloat flFactor = mix(1.0, mix(0.5, 1.0, flShade), bumpstrength);\n"
	"\tvec3 color = base.rgb * lm * flFactor;\n"
	"\t// Basic sky light: adds normal shaped light where the baked lightmap is dark,\n"
	"\t// so unlit faces still read as bump mapped instead of flat.\n"
	"\tfloat flSky = clamp(dot(N, sundir) * 0.5 + 0.5, 0.0, 1.0);\n"
	"\tcolor += base.rgb * skystrength * flSky * (1.0 - flLit);\n"
	"\tgl_FragColor = vec4(color, base.a);\n"
	"}\n";

char dynlight_fp[] =
	"#version 120\n"
	"uniform sampler3D attenuationtex;\n"
	"uniform sampler2D glossmap;\n"
	"uniform samplerCube shadowcube;\n"
	"uniform sampler2D normalmap;\n"
	"uniform vec3 lightpos;\n"
	"uniform vec3 campos;\n"
	"uniform float lightradius;\n"
	"uniform float shadowbias;\n"
	"uniform float shadowsoftness;\n"
	"uniform float shadowres;\n"
	"uniform float shadowfilter;\n"
	"uniform float specularpower;\n"
	"uniform float specularscale;\n"
	"float SampleShadow(vec3 rel)\n"
	"{\n"
	"	float axis = max(max(abs(rel.x), abs(rel.y)), abs(rel.z));\n"
	"	float dist = axis * lightradius * 2.0;\n"
	"	float depth = textureCube(shadowcube, rel).r;\n"
	"	float occluder = 1.0 / max(1.0 - depth, 0.000001);\n"
	"	float flBias = shadowbias + dist * (2.0 / shadowres) * shadowsoftness * 1.5;\n"
	"	return (dist - flBias <= occluder) ? 1.0 : 0.0;\n"
	"}\n"
	"void FaceAxes(vec3 rel, out vec3 axisU, out vec3 axisV)\n"
	"{\n"
	"	vec3 a = abs(rel);\n"
	"	if (a.x >= a.y && a.x >= a.z)\n"
	"	{\n"
	"		axisU = vec3(0.0, 0.0, rel.x > 0.0 ? -1.0 : 1.0);\n"
	"		axisV = vec3(0.0, -1.0, 0.0);\n"
	"	}\n"
	"	else if (a.y >= a.z)\n"
	"	{\n"
	"		axisU = vec3(1.0, 0.0, 0.0);\n"
	"		axisV = vec3(0.0, 0.0, rel.y > 0.0 ? 1.0 : -1.0);\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		axisU = vec3(rel.z > 0.0 ? 1.0 : -1.0, 0.0, 0.0);\n"
	"		axisV = vec3(0.0, -1.0, 0.0);\n"
	"	}\n"
	"}\n"
	"uniform float usebump;\n"
	"vec3 BumpNormal(vec3 worldpos, vec2 uv)\n"
	"{\n"
	"	vec3 N = normalize(gl_TexCoord[3].xyz);\n"
	"	if (usebump < 0.5)\n"
	"		return N;\n"
	"	// Scale up before differentiating so the frame cannot degenerate up close\n"
	"	vec3 wsp = worldpos * 64.0;\n"
	"	vec3 dp2perp = cross(dFdy(wsp), N);\n"
	"	vec3 dp1perp = cross(N, dFdx(wsp));\n"
	"	vec2 duv1 = dFdx(uv);\n"
	"	vec2 duv2 = dFdy(uv);\n"
	"	vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;\n"
	"	vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;\n"
	"	float flMax = max(dot(T, T), dot(B, B));\n"
	"	if (flMax < 1.0e-12)\n"
	"		return N;\n"
	"	float invmax = inversesqrt(flMax);\n"
	"	mat3 tbn = mat3(T * invmax, B * invmax, N);\n"
	"\tvec3 nmap = texture2D(normalmap, uv).xyz;\n"
	"	if (dot(nmap, nmap) < 0.01)\n"
	"		return N;\n"
	"	return normalize(tbn * (nmap * 2.0 - 1.0));\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec3 coord = gl_TexCoord[0].xyz;\n"
	"	vec3 rel = coord - 0.5;\n"
	"	vec3 worldrel = rel * (lightradius * 2.0);\n"
	"	vec3 worldpos = lightpos + worldrel;\n"
	"	vec2 uv = gl_TexCoord[1].xy;\n"
	"\t// Normal mapping removed: use the geometric normal\n"
	"\tvec3 N = BumpNormal(worldpos, uv);\n"
	"	vec3 L = normalize(-worldrel);\n"
	"	float flGloss = texture2D(glossmap, uv).r;\n"
	"	float flSpec = 0.0;\n"
	"	if (flGloss > 0.0 && specularscale > 0.0)\n"
	"	{\n"
	"		vec3 H = normalize(L + normalize(campos - worldpos));\n"
	"		flSpec = pow(max(dot(N, H), 0.0), specularpower) * flGloss * specularscale;\n"
	"	}\n"
	"	// Half lambert keeps the broad falloff the old attenuation only pass had while\n"
	"	// still letting the bump show.\n"
	"	// Half lambert with a lift, so the overall brightness stays close to the old\n"
	"	// attenuation only pass instead of going dark and cold on us\n"
	"	float flNDL = clamp((dot(N, L) * 0.5 + 0.5) * 1.5, 0.0, 1.0);\n"
	"	float flDiffuse = flNDL + flSpec;\n"
	"	float shadow;\n"
	"	if (shadowfilter > 0.5)\n"
	"	{\n"
	"		vec3 axisU, axisV;\n"
	"		FaceAxes(rel, axisU, axisV);\n"
	"		float axis = max(max(abs(rel.x), abs(rel.y)), abs(rel.z));\n"
	"		float flStep = axis * (2.0 / shadowres) * shadowsoftness;\n"
	"		vec3 stepU = axisU * flStep;\n"
	"		vec3 stepV = axisV * flStep;\n"
	"		shadow = 0.0;\n"
	"		for (int y = -1; y <= 1; y++)\n"
	"		{\n"
	"			for (int x = -1; x <= 1; x++)\n"
	"				shadow += SampleShadow(rel + stepU * float(x) + stepV * float(y));\n"
	"		}\n"
	"		shadow /= 9.0;\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		shadow = SampleShadow(rel);\n"
	"	}\n"
	"	vec3 atten = texture3D(attenuationtex, coord).rgb;\n"
	"	gl_FragColor = vec4(gl_Color.rgb * atten * shadow * flDiffuse, 1.0);\n"
	"}\n";

// Same for spot lights. The cookie, the shadow map and the axial distance all come from
// the texture coordinates the fixed function path already generates, so the projection
// stays identical to the working path. The world position is rebuilt from the light basis
// only so the surface normal and the view vector can be dotted against the light.
char dynspot_fp[] =
	"#version 120\n"
	"uniform sampler2D cookie;\n"
	"uniform sampler2D normalmap;\n"
	"uniform sampler2D glossmap;\n"
	"uniform sampler2DShadow shadowmap;\n"
	"uniform vec3 lightpos;\n"
	"uniform vec3 spotx;\n"
	"uniform vec3 spoty;\n"
	"uniform vec3 spotz;\n"
	"uniform vec3 campos;\n"
	"uniform float lightradius;\n"
	"uniform float spotflsize;\n"
	"uniform float shadowsize;\n"
	"uniform float specularpower;\n"
	"uniform float specularscale;\n"
	"uniform float usebump;\n"
	"uniform float spotdebug;\n"
	"vec3 BumpNormal(vec3 worldpos, vec2 uv)\n"
	"{\n"
	"	vec3 N = normalize(gl_TexCoord[3].xyz);\n"
	"	if (usebump < 0.5)\n"
	"		return N;\n"
	"	// Scale up before differentiating so the frame cannot degenerate up close\n"
	"	vec3 wsp = worldpos * 64.0;\n"
	"	vec3 dp2perp = cross(dFdy(wsp), N);\n"
	"	vec3 dp1perp = cross(N, dFdx(wsp));\n"
	"	vec2 duv1 = dFdx(uv);\n"
	"	vec2 duv2 = dFdy(uv);\n"
	"	vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;\n"
	"	vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;\n"
	"	float flMax = max(dot(T, T), dot(B, B));\n"
	"	if (flMax < 1.0e-12)\n"
	"		return N;\n"
	"	float invmax = inversesqrt(flMax);\n"
	"	mat3 tbn = mat3(T * invmax, B * invmax, N);\n"
	"\tvec3 nmap = texture2D(normalmap, uv).xyz;\n"
	"	if (dot(nmap, nmap) < 0.01)\n"
	"		return N;\n"
	"	return normalize(tbn * (nmap * 2.0 - 1.0));\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec4 coord = gl_TexCoord[0];\n"
	"	float flAxial = coord.w;\n"
	"	if (flAxial <= 0.0)\n"
	"	{\n"
	"		gl_FragColor = vec4(0.0);\n"
	"		return;\n"
	"	}\n"
	"	vec2 proj = coord.xy / flAxial;\n"
	"	vec2 ndc = proj * 2.0 - 1.0;\n"
	"	vec3 worldpos = lightpos + spotx * (ndc.x * spotflsize * flAxial) + spoty * (ndc.y * spotflsize * flAxial) + spotz * flAxial;\n"
	"	vec3 L = normalize(lightpos - worldpos);\n"
	"	vec2 uv = gl_TexCoord[1].xy;\n"
	"\t// Normal mapping removed: use the geometric normal\n"
	"\tvec3 N = BumpNormal(worldpos, uv);\n"
	"	float flGloss = texture2D(glossmap, uv).r;\n"
	"	float flSpec = 0.0;\n"
	"	if (flGloss > 0.0 && specularscale > 0.0)\n"
	"	{\n"
	"		vec3 H = normalize(L + normalize(campos - worldpos));\n"
	"		// A spotlight hangs at the eye, so the Blinn half vector collapses onto the\n"
	"		// view direction and the highlight never lands anywhere visible. Use the\n"
	"		// face to light angle instead: that gives the bright round sheen a beam\n"
	"		// leaves on the surface it hits straight on.\n"
	"		float flPow = max(specularpower * 0.35, 2.0);\n"
	"		// Broad sheen keeps the beam visible from the eye position, the sharp Blinn\n"
	"		// term is what reacts to the bump relief, so the two read as one surface.\n"
	"		float flSheen = pow(abs(dot(N, L)), flPow) * 0.30;\n"
	"		float flSharp = pow(max(dot(N, H), 0.0), specularpower);\n"
	"		flSpec = (flSheen + flSharp) * flGloss * specularscale;\n"
	"	}\n"
	"	vec3 sc = gl_TexCoord[2].xyz / gl_TexCoord[2].w;\n"
	"	float flStep = shadowsize / 512.0;\n"
	"	float shadow = 0.0;\n"
	"	for (int y = -1; y <= 1; y++)\n"
	"	{\n"
	"		for (int x = -1; x <= 1; x++)\n"
	"			shadow += shadow2D(shadowmap, sc + vec3(flStep * float(x), flStep * float(y), 0.0)).r;\n"
	"	}\n"
	"	shadow /= 9.0;\n"
	"	float atten = clamp(1.0 - (flAxial * flAxial) / (lightradius * lightradius), 0.0, 1.0);\n"
	"	// Half lambert with a lift, so the overall brightness stays close to the old\n"
	"	// attenuation only pass instead of going dark and cold on us\n"
	"	float flNDL = clamp((dot(N, L) * 0.5 + 0.5) * 1.5, 0.0, 1.0);\n"
	"\t// Specular rides the shadow term, so a shadowed face gets no highlight\n"
	"\t// Diffuse is tinted by the light color, the highlight is white and rides the\n"
	"\t// cookie, so a dim light still shows a bright sheen where it hits head on.\n"
	"\tif (spotdebug > 1.5)\n"
	"\t{\n"
	"\t\tgl_FragColor = vec4(vec3(flGloss), 1.0);\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tif (spotdebug > 0.5)\n"
	"\t{\n"
	"\t\tgl_FragColor = vec4(vec3(flSpec), 1.0);\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tvec3 cookiec = texture2D(cookie, proj).rgb;\n"
	"\tvec3 lit = gl_Color.rgb * cookiec * atten * shadow * flNDL;\n"
	"\tlit += vec3(flSpec) * shadow * cookiec;\n"
	"\tgl_FragColor = vec4(lit, 1.0);\n"
	"}\n";

//===========================================
//	GLSL SHADERS
//===========================================

/*
====================
Shutdown

====================
*/
void CBSPRenderer::Shutdown()
{
	FreeBuffer();

	// Clear previous
	if (m_iNumSurfaces != 0)
	{
		delete[] m_pSurfaces;
		m_pSurfaces = nullptr;
		m_iNumSurfaces = NULL;
	}

	ClearDetailObjects();
	DeleteDecals();
}

/*
====================
Init

====================
*/
void CBSPRenderer::Init()
{
	//
	// Check extensions
	//
	if (!ExtensionSupported("GL_ARB_multitexture"))
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "VIDEO ERROR: Your hardware does not support multitexturing!\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		gEngfuncs.pfnClientCmd("quit\n");
	}

	if (!ExtensionSupported("ARB_vertex_buffer_object"))
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "VIDEO ERROR: Your hardware does not support vertex buffer objects!\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		gEngfuncs.pfnClientCmd("quit\n");
	}

	glGetIntegerv(GL_MAX_TEXTURE_UNITS_ARB, &m_iTUSupport);
	if (m_iTUSupport < 3)
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "VIDEO ERROR: Your hardware does not support enough multitexture units!\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		gEngfuncs.pfnClientCmd("quit\n");
	}

	if (ExtensionSupported("GL_NV_fog_distance"))
	{
		// Radial fog is supported
		m_bRadialFogSupport = true;
	}

	if (ExtensionSupported("GL_ARB_shader_objects") && ExtensionSupported("GL_ARB_vertex_shader") && ExtensionSupported("GL_ARB_fragment_shader") && ExtensionSupported("GL_ARB_shading_language_100") && CGLSLShader::LoadFunctions())
	{
		// Shaders are supported
		m_bShaderSupport = true;
		m_bDontPromptShaders = true;
	}

	if (ExtensionSupported("GL_ARB_fragment_program_shadow") && !ExtensionSupported("PARANOIA_HACKS_V1"))
	{
		m_bShadowPCFSupport = true;
		m_bDontPromptShadowPCF = true;
	}

	if (ExtensionSupported("GL_ARB_shadow") && !ExtensionSupported("PARANOIA_HACKS_V1"))
	{
		m_bShadowSupport = true;
		m_bDontPromptShadow = true;
	}

	if ((ExtensionSupported("GL_ARB_texture_cube_map") || ExtensionSupported("GL_EXT_texture_cube_map") || ExtensionSupported("GL_NV_texture_cube_map")) && !ExtensionSupported("PARANOIA_HACKS_V1"))
	{
		m_bCubeShadowSupport = true;
	}

	if (!ExtensionSupported("PARANOIA_HACKS_V1"))
	{
		m_bDontPromptParanoia = true;
	}

	//
	// Load our OGL functions
	//

	glActiveTextureARB = (PFNGLACTIVETEXTUREARBPROC)wglGetProcAddress("glActiveTextureARB");
	glClientActiveTextureARB = (PFNGLCLIENTACTIVETEXTUREARBPROC)wglGetProcAddress("glClientActiveTextureARB");
	glMultiTexCoord2fARB = (PFNGLMULTITEXCOORD2FARBPROC)wglGetProcAddress("glMultiTexCoord2fARB");

	glBindBufferARB = (PFNGLBINDBUFFERARBPROC)wglGetProcAddress("glBindBufferARB");
	glGenBuffersARB = (PFNGLGENBUFFERSARBPROC)wglGetProcAddress("glGenBuffersARB");
	glBufferDataARB = (PFNGLBUFFERDATAARBPROC)wglGetProcAddress("glBufferDataARB");
	glDeleteBuffersARB = (PFNGLDELETEBUFFERSARBPROC)wglGetProcAddress("glDeleteBuffersARB");

	glLockArraysEXT = (PFNGLLOCKARRAYSEXTPROC)wglGetProcAddress("glLockArraysEXT");
	glUnlockArraysEXT = (PFNGLUNLOCKARRAYSEXTPROC)wglGetProcAddress("glUnlockArraysEXT");

	glTexImage3DEXT = (PFNGLTEXIMAGE3DEXTPROC)wglGetProcAddress("glTexImage3DEXT");

	glFogCoordPointer = (PFNGLFOGCOORDPOINTEREXTPROC)wglGetProcAddress("glFogCoordPointer");

	// GL 1.4 Blend Constant.
	// Used to drive Translucent Brush-Entity Alpha independently of the Texture Environment (see kRenderTransTexture in DrawBrushModel).
	glBlendColor = (PFNGLBLENDCOLORPROC)wglGetProcAddress("glBlendColor");

#ifdef HL25_UPDATE
	glUseProgram = (PFNGLUSEPROGRAMPROC)wglGetProcAddress("glUseProgram");
#endif

	//
	// Initialize basic stuff
	//

	m_iEngineLightmapIndex = current_ext_texture_id;
	current_ext_texture_id++;

	m_iDetailLightmapIndex = current_ext_texture_id;
	current_ext_texture_id++;

	// 0 normal
	AddLightStyle(0, "m");

	// 1 FLICKER (first variety)
	AddLightStyle(1, "mmnmmommommnonmmonqnmmo");

	// 2 SLOW STRONG PULSE
	AddLightStyle(2, "abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcba");

	// 3 CANDLE (first variety)
	AddLightStyle(3, "mmmmmaaaaammmmmaaaaaabcdefgabcdefg");

	// 4 FAST STROBE
	AddLightStyle(4, "mamamamamama");

	// 5 GENTLE PULSE 1
	AddLightStyle(5, "jklmnopqrstuvwxyzyxwvutsrqponmlkj");

	// 6 FLICKER (second variety)
	AddLightStyle(6, "nmonqnmomnmomomno");

	// 7 CANDLE (second variety)
	AddLightStyle(7, "mmmaaaabcdefgmmmmaaaammmaamm");

	// 8 CANDLE (third variety)
	AddLightStyle(8, "mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa");

	// 9 SLOW STROBE (fourth variety)
	AddLightStyle(9, "aaaaaaaazzzzzzzz");

	// 10 FLUORESCENT FLICKER
	AddLightStyle(10, "mmamammmmammamamaaamammma");

	// 11 SLOW PULSE NOT FADE TO BLACK
	AddLightStyle(11, "abcdefghijklmnopqrrqponmlkjihgfedcba");

	// 12 UNDERWATER LIGHT MUTATION
	AddLightStyle(12, "mmnnmmnnnmmnn");

	// 13 OFF (LRC)
	AddLightStyle(13, "a");

	// 14 SLOW FADE IN (LRC)
	AddLightStyle(14, "aabbccddeeffgghhiijjkkllmmmmmmmmmmmmmm");

	// 15 MED FADE IN (LRC)
	AddLightStyle(15, "abcdefghijklmmmmmmmmmmmmmmmmmmmmmmmmmm");

	// 16 FAST FADE IN (LRC)
	AddLightStyle(16, "acegikmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm");

	// 17 SLOW FADE OUT (LRC)
	AddLightStyle(17, "llkkjjiihhggffeeddccbbaaaaaaaaaaaaaaaa");

	// 18 MED FADE OUT (LRC)
	AddLightStyle(18, "lkjihgfedcbaaaaaaaaaaaaaaaaaaaaaaaaaaa");

	// 19 FAST FADE OUT (LRC)
	AddLightStyle(19, "kigecaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");

	m_iFrameCount = 0;
	m_iVisFrame = 0;
	m_bDontPromptShadersError = true;

	gEngfuncs.pfnAddCommand("te_dump", RenderersDumpInfo);
	gEngfuncs.pfnAddCommand("te_detail_auto", GenDetail);
	gEngfuncs.pfnAddCommand("te_exportworld", ExportWorld);

	m_pCvarDrawWorld = CVAR_CREATE("te_world", "1", 0);
	m_pCvarSpeeds = CVAR_CREATE("te_speeds", "0", 0);
	m_pCvarDetailTextures = CVAR_CREATE("te_detail", "1", 0);
	m_pCvarWorldShaders = CVAR_CREATE("te_world_shaders", "1", FCVAR_ARCHIVE);
	m_pCvarWireFrame = CVAR_CREATE("te_wireframe", "0", 0);
	m_pCvarDynamic = CVAR_CREATE("te_dynlights", "1", 0);
	m_pCvarRadialFog = CVAR_CREATE("te_radialfog", "1", 0);
	m_pCvarPCFShadows = CVAR_CREATE("te_shadows_filter", "1", FCVAR_ARCHIVE);
	m_pCvarShadows = CVAR_CREATE("te_shadows", "1", FCVAR_ARCHIVE);
	// Maximum amount of point lights that get a cube shadow map per frame.
	// Each one costs six extra shadow renders, so keep this low on slow hardware.
	m_pCvarPointShadows = CVAR_CREATE("te_shadows_point", "2", FCVAR_ARCHIVE);
	// Depth bias multiplier for the point light shadow test. Raise it if a surface
	// shadows itself, lower it if a shadow looks like it is pulled away from its caster.
	m_pCvarShadowBias = CVAR_CREATE("te_shadows_bias", "1", FCVAR_ARCHIVE);
	// PCF filter radius in shadow map texels. 0 = hard edges, ~1-2 = soft edges.
	m_pCvarShadowSoftness = CVAR_CREATE("te_shadows_softness", "1.5", FCVAR_ARCHIVE);
	// Per pixel bump mapping on dynamic lights
	m_pCvarBump = CVAR_CREATE("te_bump", "1", FCVAR_ARCHIVE);
	// 0 falls back to the fixed function base pass with no bump at all
	m_pCvarWorldBump = CVAR_CREATE("te_world_bump", "1", FCVAR_ARCHIVE);
	// Basic sky light for the first pass, gives unlit faces their own normal shading
	m_pCvarSkyDir = CVAR_CREATE("te_sky_dir", "0.35 0.35 0.87", FCVAR_ARCHIVE);
	m_pCvarSkyStrength = CVAR_CREATE("te_sky_strength", "0.25", FCVAR_ARCHIVE);
	// Specular strength, 0 disables the gloss pass
	m_pCvarSpecular = CVAR_CREATE("te_specular", "1", FCVAR_ARCHIVE);
	// 1 shows the spot specular alone, 2 shows its gloss map sample
	m_pCvarSpotDebug = CVAR_CREATE("te_spot_debug", "0", 0);
	m_pCvarSpecularPower = CVAR_CREATE("te_specular_power", "32", FCVAR_ARCHIVE);
	// Set to 0 to fall back to the old fixed function dynamic light path
	m_pCvarLightShader = CVAR_CREATE("te_lights_shader", "1", FCVAR_ARCHIVE);

	//
	// Load shaders
	//

	// Don't bother
	if (!m_bShaderSupport)
		return;

	if (!m_fogShader.CreateProgram("fog", nullptr, fog_fp))
	{
		m_bShaderSupport = false;
		m_bDontPromptShadersError = false;
		return;
	}

	if (!m_decalShader.CreateProgram("decal", nullptr, decal_fp))
	{
		m_bShaderSupport = false;
		m_bDontPromptShadersError = false;
		return;
	}

	m_decalShader.Bind();
	m_decalShader.SetUniform1i(m_decalShader.GetUniform("texture0"), 0);
	CGLSLShader::Unbind();

	if (m_bCubeShadowSupport && m_bShadowSupport)
	{
		if (!m_pointShadowShader.CreateProgram("pointshadow", nullptr, pointshadow_fp))
		{
			// Point light shadows are shader driven, disable them without killing the rest
			m_bCubeShadowSupport = false;
		}
		else
		{
			m_pointShadowShader.Bind();
			m_pointShadowShader.SetUniform1i(m_pointShadowShader.GetUniform("attenuationtex"), 0);
			m_pointShadowShader.SetUniform1i(m_pointShadowShader.GetUniform("shadowcube"), 1);
			m_pointShadowShader.SetUniform1f(m_pointShadowShader.GetUniform("shadowres"), (float)SHADOWCUBE_RESOLUTION);
			CGLSLShader::Unbind();
		}
	}

	if (!m_bShadowPCFSupport)
		return;

	if (!m_shadowShader.CreateProgram("shadow", nullptr, shadow_fp))
	{
		m_bShaderSupport = false;
		m_bDontPromptShadersError = false;
		return;
	}

	m_shadowShader.Bind();
	m_shadowShader.SetUniform1i(m_shadowShader.GetUniform("spotlighttex"), 0);
	m_shadowShader.SetUniform1i(m_shadowShader.GetUniform("attenuationtex"), 1);
	m_shadowShader.SetUniform1i(m_shadowShader.GetUniform("shadowmap"), 2);
	CGLSLShader::Unbind();

	// Bump and specular dynamic lights. The point light path needs cube maps for the
	// shadow lookup and four texture units, the spot light path needs four as well.
	if (m_iTUSupport >= 4 && m_bCubeShadowSupport && m_bShadowSupport)
	{
		if (m_dynLightShader.CreateProgram("dynlight", nullptr, dynlight_fp))
		{
			m_dynLightShader.Bind();
			m_dynLightShader.SetUniform1i(m_dynLightShader.GetUniform("attenuationtex"), 0);
			m_dynLightShader.SetUniform1i(m_dynLightShader.GetUniform("glossmap"), 1);
			m_dynLightShader.SetUniform1i(m_dynLightShader.GetUniform("shadowcube"), 2);
			m_dynLightShader.SetUniform1i(m_dynLightShader.GetUniform("normalmap"), 3);
			m_dynLightShader.SetUniform1f(m_dynLightShader.GetUniform("shadowres"), (float)SHADOWCUBE_RESOLUTION);
			CGLSLShader::Unbind();

			if (m_dynSpotShader.CreateProgram("dynspot", nullptr, dynspot_fp))
			{
				m_dynSpotShader.Bind();
				m_dynSpotShader.SetUniform1i(m_dynSpotShader.GetUniform("cookie"), 0);
				m_dynSpotShader.SetUniform1i(m_dynSpotShader.GetUniform("glossmap"), 1);
				m_dynSpotShader.SetUniform1i(m_dynSpotShader.GetUniform("shadowmap"), 2);
				m_dynSpotShader.SetUniform1i(m_dynSpotShader.GetUniform("normalmap"), 3);
				CGLSLShader::Unbind();

				m_bDynLightShader = true;

				if (m_worldBumpShader.CreateProgram("worldbump", nullptr, worldbump_fp))
				{
					m_worldBumpShader.Bind();
					m_worldBumpShader.SetUniform1i(m_worldBumpShader.GetUniform("lightmap"), 0);
					m_worldBumpShader.SetUniform1i(m_worldBumpShader.GetUniform("diffusemap"), 1);
					m_worldBumpShader.SetUniform1i(m_worldBumpShader.GetUniform("normalmap"), 2);
					CGLSLShader::Unbind();

					m_bWorldBumpPass = true;
				}
			}
			else
			{
				m_dynLightShader.Free();
			}
		}
	}

	if (m_bDynLightShader)
		gEngfuncs.Con_Printf("BSP Renderer: bump mapping and specular dynamic lights enabled.\n");

	// Mark as contents_solid
	m_dummyNode.contents = CONTENTS_SOLID;
};

/*
====================
VidInit

====================
*/
void CBSPRenderer::VidInit()
{
	if (IEngineStudio.IsHardware() == 0)
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "VIDEO ERROR: This game does not support Software mode!\nTry using the -gl parameter in the command line.\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		exit(-1);
	}
	if (IEngineStudio.IsHardware() == 2)
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "VIDEO ERROR: This game does not support DirectX!\nTry using the -gl parameter in the command line.\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		exit(-1);
	}

	if (!m_bDontPromptShaders)
		gEngfuncs.Con_Printf("ERROR! Your hardware doesn't support GLSL shaders! Advanced effects will be disabled.\n");

	if (!m_bDontPromptShadersError)
		gEngfuncs.Con_Printf("ERROR! There was an error with the shaders! Advanced effects will remain disabled.\n");

	if (!m_bDontPromptShadow)
		gEngfuncs.Con_Printf("Error! Your hardware doesn't support shadow mapping! Shadows will remain disabled.\n");

	if (!m_bDontPromptShadowPCF)
		gEngfuncs.Con_Printf("Error! Your hardware doesn't support shadow filtering! Filtering on shadows won't be available.\n");

	if (!m_bDontPromptParanoia)
		gEngfuncs.Con_Printf("Paranoia's shitty opengl32.dll was detected! This conflicts with shadow mapping! Remove this dll in order to have shadow maps.\n");

	// Clear this
	m_vSkyOrigin = Vector();
	m_vSkyWorldOrigin = Vector();

	if (m_bShadowSupport)
	{
		for (int i = 0; i < MAX_DYNLIGHTS; i++)
		{
			if (m_pDynLights[i].depth != 0u)
			{
				glDeleteTextures(1, &m_pDynLights[i].depth);
				m_pDynLights[i].depth = 0;
			}
		}
	}

	FreeShadowCubeMaps();

	// Clear all lightstyles.
	ClearLightStyleValues();
	memset(m_pDynLights, 0, sizeof(m_pDynLights));
	m_vectorDetailTextures.clear();
	m_mapDecalTexGroups.clear();
	memset(m_pNormalTextureList, 0, sizeof(m_pNormalTextureList));
	memset(m_pMultiPassTextureList, 0, sizeof(m_pMultiPassTextureList));
	memset(&m_pFlashlightTextures, 0, sizeof(m_pFlashlightTextures));
	memset(&gHUD.m_pSkyFogSettings, 0, sizeof(fog_settings_t));
	memset(&gHUD.m_pFogSettings, 0, sizeof(fog_settings_t));

	// Clear previous
	if (m_iNumSurfaces != 0)
	{
		delete[] m_pSurfaces;
		m_pSurfaces = nullptr;
		m_iNumSurfaces = NULL;
	}

	if (m_pSurfacePointersArray != nullptr)
	{
		delete[] m_pSurfacePointersArray;
		m_pSurfacePointersArray = nullptr;
	}

	if (m_pDetailObjectSurfaces != nullptr)
	{
		delete[] m_pDetailObjectSurfaces;
		m_pDetailObjectSurfaces = nullptr;
	}

	m_numDetailSurfaces = 0;

	if (m_bShadowSupport)
	{
		int iCurrentBinding;
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &iCurrentBinding);

		for (int i = 0; i < MAX_DYNLIGHTS; i++)
		{
			m_pDynLights[i].depth = current_ext_texture_id;
			current_ext_texture_id++;

			glBindTexture(GL_TEXTURE_2D, m_pDynLights[i].depth);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, DEPTHMAP_RESOLUTION, DEPTHMAP_RESOLUTION, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC_ARB, GL_LEQUAL);
			glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_INTENSITY);
		}

		glBindTexture(GL_TEXTURE_2D, iCurrentBinding);
	}

	// Get pointer to very first dynamic and entity light, key doesn't matter.
	m_pFirstELight = gEngfuncs.pEfxAPI->CL_AllocElight(0);
	m_pFirstDLight = gEngfuncs.pEfxAPI->CL_AllocDlight(0);
	m_fSkySpeed = NULL;
	m_pWorld = nullptr;
	m_iFrameCount = NULL;
	m_iVisFrame = NULL;
	m_iNumTextures = NULL;
	m_bMirroring = false;
	m_bSpecialFog = false;
	m_iNumFlashlightTextures = NULL;

	ClearDetailObjects();
	DeleteDecals();

	// A call to VidInit means a reload
	m_bReloaded = true;
}

/*
====================
ExtensionSupported

====================
*/
bool CBSPRenderer::ExtensionSupported(const char* ext)
{
	const char* extensions = (const char*)glGetString(GL_EXTENSIONS);
	const char* start = extensions;
	const char* ptr;

	while ((ptr = strstr(start, ext)) != nullptr)
	{
		// we've found, ensure name is exactly ext
		const char* end = ptr + strlen(ext);
		if ((isspace(*end) != 0) || *end == '\0')
			return true;

		start = end;
	}
	return false;
}

/*
====================
GetRenderEnts

====================
*/

/*
====================
BuildSpotShadowMatrix

Same chain SetupSpotLight builds with GL calls (bias * frustum * lookAt), done with plain
math so the model pass can have a valid spot shadow matrix without touching GL state or
depending on the world pass having run first.
====================
*/
static void BuildSpotShadowMatrix(const Vector& origin, const Vector& forward, float coneSize, float* out, bool bReversed)
{
	const float flSize = tan((M_PI / 360.0) * coneSize);
	const float flFrustum[16] = {2 / (flSize * 2), 0, 0, 0, 0, 2 / (flSize * 2), 0, 0, 0, 0, -1, -1, 0, 0, -2, 0};
	const float flBias[16] = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 0.5f, 0, 0.5f, 0.5f, 0.5f, 1.0f};

	Vector vZ = -forward;
	VectorNormalize(vZ);
	Vector vUp(0.0f, 0.0f, bReversed ? -1.0f : 1.0f);
	Vector vX, vY;
	CrossProduct(vUp, vZ, vX);
	VectorNormalize(vX);
	CrossProduct(vZ, vX, vY);
	VectorNormalize(vY);

	const float flView[16] = {
		vX[0], vY[0], vZ[0], 0.0f,
		vX[1], vY[1], vZ[1], 0.0f,
		vX[2], vY[2], vZ[2], 0.0f,
		-DotProduct(vX, origin), -DotProduct(vY, origin), -DotProduct(vZ, origin), 1.0f};

	float flTemp[16];

	// temp = frustum * view
	for (int c = 0; c < 4; c++)
	{
		for (int r = 0; r < 4; r++)
		{
			float sum = 0.0f;

			for (int k = 0; k < 4; k++)
				sum += flFrustum[k * 4 + r] * flView[c * 4 + k];

			flTemp[c * 4 + r] = sum;
		}
	}

	// out = bias * temp
	for (int c = 0; c < 4; c++)
	{
		for (int r = 0; r < 4; r++)
		{
			float sum = 0.0f;

			for (int k = 0; k < 4; k++)
				sum += flBias[k * 4 + r] * flTemp[c * 4 + k];

			out[c * 4 + r] = sum;
		}
	}
}

void CBSPRenderer::GetRenderEnts()
{
	// Clear counters
	m_iNumRenderEntities = NULL;
	m_iNumModelLights = NULL;

	cl_entity_t* pPlayer = gEngfuncs.GetLocalPlayer();
	cl_entity_t* pView = gEngfuncs.GetViewModel();

	int iMsg = pPlayer->curstate.messagenum;

	// Clear water shader class
	for (int i = 0; i < gWaterShader.m_iNumWaterEntities; i++)
		gWaterShader.m_pWaterEntities[i].draw = false;

	// Clear mirror class
	for (int i = 0; i < gMirrorManager.m_iNumMirrors; i++)
		gMirrorManager.m_pMirrors[i].draw = false;

	for (int i = 1; i < MAXRENDERENTS; i++)
	{
		cl_entity_t* pEntity = gEngfuncs.GetEntityByIndex(i);

		if (pEntity == nullptr)
			break;

		if (pEntity == pView)
			continue;

		if (pEntity->model == nullptr)
			continue;

		if (pEntity->curstate.messagenum != iMsg)
			continue;

		if ((pEntity->curstate.effects & EF_NODRAW) != 0)
			continue;

		if (((pEntity->curstate.effects & FL_MIRROR) != 0) && gMirrorManager.m_pCvarDrawMirrors->value > 0)
		{
			if (pEntity->efrag == nullptr)
				gMirrorManager.AllocNewMirror(pEntity);

			if (pEntity->efrag != nullptr)
				((cl_mirror_t*)pEntity->efrag)->draw = true;

			continue;
		}

		if (((pEntity->curstate.effects & FL_WATERSHADER) != 0) && m_bShaderSupport && gWaterShader.m_pCvarWaterShader->value > 0)
		{
			if (pEntity->efrag == nullptr)
				gWaterShader.AddEntity(pEntity);

			if (pEntity->efrag != nullptr)
				((cl_water_t*)pEntity->efrag)->draw = true;

			continue;
		}

		if ((pEntity->curstate.effects & FL_ELIGHT) != 0)
		{
			// Entity lights go through the dynamic light list, so the world gets them too
			// (bump, specular and shadows). Studio models still see them, GetAdditionalLights
			// turns every dynamic light into a model light.
			cl_dlight_t* dlight = CL_AllocDLight(pEntity->index);

			dlight->color.x = (float)pEntity->curstate.rendercolor.r / 255;
			dlight->color.y = (float)pEntity->curstate.rendercolor.g / 255;
			dlight->color.z = (float)pEntity->curstate.rendercolor.b / 255;
			dlight->radius = pEntity->curstate.renderamt * 9.5;
			dlight->origin = pEntity->origin;
			dlight->die = gEngfuncs.GetClientTime() + 1;
			continue;
		}

		if ((pEntity->curstate.effects & FL_DLIGHT) != 0)
		{
			cl_dlight_t* dlight = CL_AllocDLight(pEntity->index);

			dlight->color.x = (float)pEntity->curstate.rendercolor.r / 255;
			dlight->color.y = (float)pEntity->curstate.rendercolor.g / 255;
			dlight->color.z = (float)pEntity->curstate.rendercolor.b / 255;
			dlight->radius = pEntity->curstate.renderamt;
			dlight->origin = pEntity->curstate.origin;
			dlight->die = gEngfuncs.GetClientTime() + 1;
			continue;
		}

		if ((pEntity->curstate.effects & FL_SPOTLIGHT) != 0)
		{
			if (!m_bShaderSupport || m_pCvarWorldShaders->value < 1)
				continue;

			if (pEntity->curstate.body >= m_iNumFlashlightTextures)
			{
				gEngfuncs.Con_Printf("Texture index greater than the amount of flashlight textures loaded!\n");
				continue;
			}

			cl_dlight_t* dlight = CL_AllocDLight(pEntity->index);

			dlight->color.x = (float)pEntity->curstate.rendercolor.r / 255;
			dlight->color.y = (float)pEntity->curstate.rendercolor.g / 255;
			dlight->color.z = (float)pEntity->curstate.rendercolor.b / 255;
			dlight->radius = pEntity->curstate.renderamt;
			dlight->origin = pEntity->curstate.origin;
			dlight->cone_size = pEntity->curstate.scale;
			dlight->angles = pEntity->angles;
			dlight->die = gEngfuncs.GetClientTime() + 1;
			dlight->textureindex = m_pFlashlightTextures[pEntity->curstate.body]->iIndex;
			dlight->noshadow = pEntity->curstate.sequence;

			dlight->frustum.SetFrustum(dlight->angles, dlight->origin, dlight->cone_size * 1.2, dlight->radius);
			continue;
		}

		if ((pEntity->curstate.effects & EF_LIGHT) != 0)
		{
			cl_dlight_t* dlight = CL_AllocDLight(pEntity->index);

			dlight->color.x = 1.0;
			dlight->color.y = 1.0;
			dlight->color.z = 1.0;
			dlight->radius = 500;
			dlight->origin = pEntity->curstate.origin;
			dlight->die = gEngfuncs.GetClientTime() + 1;
			dlight->decay = 500;
			continue;
		}

		if (pEntity->model->type == mod_brush || pEntity->model->type == mod_studio)
		{
			m_pRenderEntities[m_iNumRenderEntities] = pEntity;
			m_iNumRenderEntities++;
		}
	}

	m_bGotAdditional = false;

	dlight_t* el = m_pFirstELight;
	int iElights = 0;
	for (int i = 0; i < MAX_GOLDSRC_ELIGHTS; i++, el++)
	{
		if (el->die < gEngfuncs.GetClientTime() || (el->radius == 0.0f))
			continue;

		if (iElights >= 4 || m_iNumModelLights >= MAX_MODEL_LIGHTS)
			break;

		iElights++;

		mlight_t* mlight = &m_pModelLights[m_iNumModelLights];
		m_iNumModelLights++;

		mlight->color.x = (float)el->color.r / 255;
		mlight->color.y = (float)el->color.g / 255;
		mlight->color.z = (float)el->color.b / 255;
		mlight->radius = el->radius * 2;
		mlight->origin = el->origin;
		mlight->mins.x = mlight->origin.x - mlight->radius;
		mlight->mins.y = mlight->origin.y - mlight->radius;
		mlight->mins.z = mlight->origin.z - mlight->radius;
		mlight->maxs.x = mlight->origin.x + mlight->radius;
		mlight->maxs.y = mlight->origin.y + mlight->radius;
		mlight->maxs.z = mlight->origin.z + mlight->radius;
		mlight->flashlight = false;
		mlight->spotcos = 0;
		mlight->shadowcube = 0u;
		mlight->dlightindex = -1;
	}

	int iSpotLights = 0;
	int iPointLights = 0;
	cl_dlight_t* dl = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < gEngfuncs.GetClientTime() || (dl->radius == 0.0f))
			continue;

		// 4 spots and 4 points at most, the rest of the slots go to elights
		if (dl->cone_size != 0.0f)
		{
			if (iSpotLights >= 4)
				continue;
		}
		else if (iPointLights >= 4)
			continue;

		if (m_iNumModelLights >= MAX_MODEL_LIGHTS)
			break;

		if (dl->cone_size != 0.0f)
			iSpotLights++;
		else
			iPointLights++;

		mlight_t* mlight = &m_pModelLights[m_iNumModelLights];

		mlight->shadowcube = dl->depthcube;
		mlight->dlightindex = i;
		mlight->color.x = dl->color.x;
		mlight->color.y = dl->color.y;
		mlight->color.z = dl->color.z;
		mlight->radius = dl->radius;
		mlight->origin = dl->origin;
		mlight->mins.x = dl->origin.x - mlight->radius;
		mlight->mins.y = dl->origin.y - mlight->radius;
		mlight->mins.z = dl->origin.z - mlight->radius;
		mlight->maxs.x = dl->origin.x + mlight->radius;
		mlight->maxs.y = dl->origin.y + mlight->radius;
		mlight->maxs.z = dl->origin.z + mlight->radius;
		mlight->spotcos = 0;

		if (dl->key == -666)
			mlight->flashlight = true;
		else
			mlight->flashlight = false;

		if (dl->cone_size != 0.0f)
		{
			Vector vAngles = dl->angles;
			FixVectorForSpotlight(vAngles);
			AngleVectors(vAngles, mlight->forward, nullptr, nullptr);
			mlight->spotcos = dl->cone_size;

		BuildSpotShadowMatrix(dl->origin, mlight->forward, dl->cone_size, mlight->spotmatrix, IsPitchReversed(dl->angles[PITCH]) != 0);
			mlight->frustum = &dl->frustum;
		}

		m_iNumModelLights++;
	}
}

/*
====================
AddEntity

====================
*/
void CBSPRenderer::AddEntity(cl_entity_t* pEntity)
{
	if (pEntity->model->type != mod_studio)
		return;

	m_pRenderEntities[m_iNumRenderEntities] = pEntity;
	m_iNumRenderEntities++;
}

/*
====================
GetAdditionalLights

====================
*/
void CBSPRenderer::GetAdditionalLights()
{
	if (m_bGotAdditional)
		return;

	// Got them all
	m_bGotAdditional = true;

	cl_entity_t* pLight = gPropManager.m_pModelLights;
	for (int i = 0; i < gPropManager.m_iNumModelLights; i++, pLight++)
	{
		if ((m_pPVS[pLight->visframe >> 3] & (1 << (pLight->visframe & 7))) != 0)
		{
			mlight_t* mlight = &m_pModelLights[m_iNumModelLights];
			m_iNumModelLights++;

			mlight->color.x = (float)pLight->curstate.rendercolor.r / 255;
			mlight->color.y = (float)pLight->curstate.rendercolor.g / 255;
			mlight->color.z = (float)pLight->curstate.rendercolor.b / 255;
			mlight->radius = pLight->curstate.renderamt * 9.5;
			mlight->origin = pLight->curstate.origin;
			mlight->mins.x = mlight->origin.x - mlight->radius;
			mlight->mins.y = mlight->origin.y - mlight->radius;
			mlight->mins.z = mlight->origin.z - mlight->radius;
			mlight->maxs.x = mlight->origin.x + mlight->radius;
			mlight->maxs.y = mlight->origin.y + mlight->radius;
			mlight->maxs.z = mlight->origin.z + mlight->radius;

			mlight->flashlight = false;
			mlight->spotcos = 0;
		}
	}
}

/*
====================
AddLightStyle

====================
*/
void CBSPRenderer::AddLightStyle(size_t index, const std::string& strStyle)
{
	// Check if vector is big enough
	// If not, resize it
	if (index >= m_vectorLightStyles.size())
	{
		m_vectorLightStyles.resize(index + 1);
	}

	m_vectorLightStyles[index] = LightStyle(strStyle, 256);
}

/*
====================
ClearLightStyleValues

====================

*/
void CBSPRenderer::ClearLightStyleValues()
{
	for (auto& style : m_vectorLightStyles)
	{
		std::get<1>(style) = 0;
	}
}

/*
====================
GetLightStyleValue

====================
*/
int CBSPRenderer::GetLightStyleValue(int index)
{
	if (index < 0 || static_cast<size_t>(index) >= m_vectorLightStyles.size())
		return 256;
	return std::get<1>(m_vectorLightStyles[index]);
}

/*
====================
FilterEntities

====================
*/
int CBSPRenderer::FilterEntities(int type, struct cl_entity_s* pEntity, const char* modelname)
{
	if (pEntity->model->type == mod_brush)
		return FALSE;

	if ((pEntity->curstate.effects & FL_DLIGHT) != 0)
		return FALSE;

	if ((pEntity->curstate.effects & FL_ELIGHT) != 0)
		return FALSE;

	if ((pEntity->curstate.effects & FL_SPOTLIGHT) != 0)
		return FALSE;

	return TRUE;
}

/*
====================
SetupPreFrame

====================
*/
void CBSPRenderer::SetupPreFrame(ref_params_t* pparams)
{
	// Get the leaf we're on
	m_pWorld = IEngineStudio.GetModelByIndex(1);
	m_pViewLeaf = Mod_PointInLeaf(pparams->vieworg, m_pWorld);

	// Point light shadow maps are picked from the viewer position
	VectorCopy(pparams->vieworg, m_vShadowViewOrigin);

	// Cube shadow maps are rebuilt every frame, make sure no light keeps a stale one
	for (int i = 0; i < MAX_DYNLIGHTS; i++)
		m_pDynLights[i].cubeshadow = false;

	// Ensure proper shadow maps
	SetupSpotlightVis();

	// Get current vis data
	m_pPVS = Mod_LeafPVS(m_pViewLeaf, m_pWorld);

	// Get additional lights here
	GetAdditionalLights();

	// Bind VBO at frame start
	glBindBufferARB(GL_ARRAY_BUFFER_ARB, m_uiBufferIndex);

	// Set pointers up at start of frame
	glVertexPointer(3, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, pos));
	glNormalPointer(GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, normal));

	if (m_bSpecialFog)
		glFogCoordPointer(GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, fogcoord));
}

/*
====================
SetupSpotlightVis

====================
*/
void CBSPRenderer::SetupSpotlightVis()
{
	if (!m_bShaderSupport || m_pCvarWorldShaders->value < 1)
		return;

	if (!m_bShadowSupport || m_pCvarShadows->value < 1)
		return;

	float flTime = gEngfuncs.GetClientTime();
	cl_dlight_t* pLight = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, pLight++)
	{
		if (pLight->die <= flTime || (pLight->radius == 0.0f) || (pLight->cone_size == 0.0f) || pLight->key == -666)
			continue;

		// Make sure the spotlight sees it's polygons
		mleaf_t* pLeaf = Mod_PointInLeaf(pLight->origin, m_pWorld);
		R_MarkLeaves(pLeaf);
	}
}
/*
====================
CheckTextures

====================
*/
void CBSPRenderer::CheckTextures()
{
	model_t* pWorld = IEngineStudio.GetModelByIndex(1);
	if (!pWorld)
		return;

	for (int i = 0; i < pWorld->numtextures; i++)
	{
		if (!pWorld->textures[i])
			continue;

		std::string textureName = pWorld->textures[i]->name;

		if (textureName == "origin" || textureName == "clip" || textureName == "null" ||
			textureName == "skip" || textureName == "hint")
		{
			continue;
		}

		FranUtils::StringUtils::LowerCase_Ref(textureName);

		if (gTextureLoader.TextureHasFlag("world", textureName, TEXFLAG_ALTERNATE))
		{
			gEngfuncs.Con_DPrintf("World has '%s' marked as using an alternate texture.\n", pWorld->textures[i]->name);

			std::string filePath = "gfx/textures/world/" + textureName + ".dds";
			cl_texture_t* pTexture = gTextureLoader.LoadTexture(filePath, pWorld->textures[i]->gl_texturenum);

			if (pTexture)
			{
				gEngfuncs.Con_DPrintf("Loaded '%s'\n", filePath.c_str());
				continue;
			}
		}

		gTextureLoader.LoadWADTexture(textureName, pWorld->textures[i]->gl_texturenum);
	}
}
/*
====================
SetupRenderer

====================
*/
void CBSPRenderer::SetupRenderer()
{
	if (!m_bReloaded)
		return;

	glPushAttrib(GL_TEXTURE_BIT);

	// Get pointer to world
	m_pWorld = IEngineStudio.GetModelByIndex(1);
	m_bReloaded = false;

	if (m_pWorld == nullptr)
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "FATAL ERROR: Failed to get world!\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		exit(-1);
	}

	// Swap the engine cache for models
	gTextureLoader.LoadTextureScript();
	gPropManager.GenerateEntityList();
	gTextureLoader.LoadWADFiles();

	g_StudioRenderer.StudioSwapEngineCache();
	CheckTextures(); // Do it for world seperately
	gWaterShader.LoadScript();

	LoadDecals();
	CreateTextures();
	LoadDetailFile();

	UploadLightmaps();
	LoadDetailTextures();
	GenerateVertexArray();



	InitSky();
	RemoveSky();

	gTextureLoader.FreeWADFiles();
	gPropManager.ClearEntityData();

	glPopAttrib();
}

/*
====================
RendererRefDef

====================
*/
void CBSPRenderer::RendererRefDef(ref_params_t* pparams)
{
	gHUD.viewFrustum.SetFrustum(pparams->viewangles, pparams->vieworg, gHUD.m_iFOV, gHUD.m_pFogSettings.end, true);
	VectorCopy(pparams->viewangles, m_vViewAngles);
	VectorCopy(pparams->vieworg, m_vRenderOrigin);

	gParticleEngine.m_iNumParticles = NULL;
	m_iBrushPolyCounter = NULL;
	m_iWorldPolyCounter = NULL;
	m_iStudioPolyCounter = NULL;
	m_pWorld = IEngineStudio.GetModelByIndex(1);

	// Advance frame count here
	m_iFrameCount++;

	// Clear HL's dlight array
	dlight_t* dl = m_pFirstDLight;
	for (int i = 0; i < MAX_GOLDSRC_DLIGHTS; i++, dl++)
		memset(dl, 0, sizeof(dlight_t));

	PushDynLights();
	ClearToFogColor();
	DisableWorldDrawing(pparams);

	if (pparams->onlyClientDraw == 0)
		m_bCanDraw = true;
};

/*
====================
DisableWorldDrawing

====================
*/
void CBSPRenderer::DisableWorldDrawing(ref_params_t* pparams)
{
	if (m_pTrueRootNode != nullptr)
	{
		gEngfuncs.Con_Printf("%s - Called without having been restored first!\n");
		return;
	}

	m_pTrueRootNode = m_pWorld->nodes;
	m_pWorld->nodes = &m_dummyNode;
};

/*
====================
RestoreWorldDrawing

====================
*/
void CBSPRenderer::RestoreWorldDrawing()
{
	// Shouldn't happen
	if (m_pTrueRootNode == nullptr)
		return;

	// Restore and clear pointer
	m_pWorld->nodes = m_pTrueRootNode;
	m_pTrueRootNode = nullptr;

	// Mark all leaves with current visframe
	R_MarkLeaves(m_pViewLeaf);
};

/*
====================
RemoveSky

====================
*/
void CBSPRenderer::RemoveSky()
{
	bool foundSky = false;
	msurface_t* surfaces = m_pWorld->surfaces;
	for (int i = 0; i < m_pWorld->numsurfaces; i++)
	{
		if ((surfaces[i].flags & SURF_DRAWSKY) != 0)
		{
			glpoly_t* p = surfaces[i].polys;
			p->numverts = -p->numverts;
			foundSky = true;
		}
	}

	if (!foundSky)
		m_bDrawSky = false;
};

/*
====================
ClearDetailObjects

====================
*/
void CBSPRenderer::ClearDetailObjects()
{
	for (int i = 0; i < m_numDetailSurfaces; i++)
	{
		msurface_t* psurf = &m_pDetailObjectSurfaces[i];

		if (psurf->polys != nullptr)
			free(psurf->polys);

		
			delete psurf->plane;

		
			delete psurf->texinfo;
	}

	memset(m_pDetailObjects, 0, sizeof(m_pDetailObjects));
	m_iNumDetailObjects = NULL;
	m_iNumDetailSurfaces = NULL;
}

/*
====================
LoadDetailFile

Comment: BLARGH
====================
*/
void CBSPRenderer::LoadDetailFile()
{
	char szPath[64];
	char szFile[64];
	sprintf(szFile, "%s", m_pWorld->name);
	strcpy(&szFile[strlen(szFile) - 3], "edd");

	int iOffset = 0;
	byte* pFile = gEngfuncs.COM_LoadFile(szFile, 5, nullptr);
	if (pFile == nullptr)
		return;

	bool bNeedsUpload[MAX_LIGHTMAPS];
	memset(bNeedsUpload, 0, sizeof(bNeedsUpload));

	std::vector<msurface_t> surfacesArray;

	memcpy(&m_iNumDetailObjects, &pFile[iOffset], sizeof(int));
	iOffset += 4;
	for (int i = 0; i < m_iNumDetailObjects; i++)
	{
		memcpy(&m_pDetailObjects[i].mins, &pFile[iOffset], sizeof(Vector));
		iOffset += 12;
		memcpy(&m_pDetailObjects[i].maxs, &pFile[iOffset], sizeof(Vector));
		iOffset += 12;

		int iNumSurfaces = 0;
		memcpy(&iNumSurfaces, &pFile[iOffset], sizeof(int));
		iOffset += 4;

		if (iNumSurfaces == 0)
			continue;

		m_pDetailObjects[i].firstsurface = surfacesArray.size();
		surfacesArray.resize(surfacesArray.size() + iNumSurfaces);
		m_pDetailObjects[i].numsurfaces = iNumSurfaces;
		m_iNumDetailSurfaces += iNumSurfaces;

		msurface_t* psurfaces = &surfacesArray[m_pDetailObjects[i].firstsurface];
		for (int j = 0; j < iNumSurfaces; j++)
		{
			char szTexName[16];
			memcpy(&szTexName, &pFile[iOffset], sizeof(char) * 16);
			iOffset += 16;
			memset(psurfaces[j].styles, 255, sizeof(byte) * 4);

			int iVertnum = 0;
			memcpy(&psurfaces[j].lightmaptexturenum, &pFile[iOffset], sizeof(int));
			iOffset += 4;
			memcpy(&iVertnum, &pFile[iOffset], sizeof(int));
			iOffset += 4;

			int iPlusVerts = iVertnum - 4;
			if (iPlusVerts < 0)
				iPlusVerts = 0;

			psurfaces[j].polys = (glpoly_t*)malloc(sizeof(glpoly_t) + sizeof(float) * VERTEXSIZE * iPlusVerts);

			glpoly_t* pPoly = psurfaces[j].polys;
			pPoly->chain = nullptr;
			pPoly->flags = NULL;
			pPoly->next = nullptr;
			pPoly->numverts = NULL;
			memset(pPoly->verts, 0, sizeof(float) * VERTEXSIZE * 4);
			pPoly->numverts = iVertnum;

			psurfaces[j].plane = new mplane_t;
			memset(psurfaces[j].plane, 0, sizeof(mplane_t));
			memcpy(&psurfaces[j].plane->normal, &pFile[iOffset], sizeof(Vector));
			iOffset += 12;
			memcpy(&psurfaces[j].plane->dist, &pFile[iOffset], sizeof(float));
			iOffset += 4;

			psurfaces[j].texinfo = new mtexinfo_t;
			memset(psurfaces[j].texinfo, 0, sizeof(mtexinfo_t));

			// Mark as transparent
			if (szTexName[0] == '{' && m_pDetailObjects[i].rendermode != kRenderTransAlpha)
				m_pDetailObjects[i].rendermode = kRenderTransAlpha;

			// See if we already have it
			int k;
			for (k = 0; k < m_iNumTextures; k++)
			{
				if (strcmp(m_pNormalTextureList[k].name, szTexName) == 0)
				{
					psurfaces[j].texinfo->texture = &m_pNormalTextureList[k];
					break;
				}
			}

			if (k == m_iNumTextures)
			{
				cl_texture_t* pTexture = nullptr;
				psurfaces[j].texinfo->texture = &m_pNormalTextureList[m_iNumTextures];
				texture_t* pMultiPass = &m_pMultiPassTextureList[m_iNumTextures];
				m_iNumTextures++;

				// See if it's alternate flagged
				if (gTextureLoader.TextureHasFlag("world", szTexName, TEXFLAG_ALTERNATE))
				{
					sprintf(szPath, "gfx/textures/world/%s.dds", szTexName);
					pTexture = gTextureLoader.LoadTexture(szPath);
				}

				// Just load it from a WAD then
				if (pTexture == nullptr)
					pTexture = gTextureLoader.LoadWADTexture(szTexName);

				if (pTexture == nullptr)
				{
					gEngfuncs.Con_Printf("Error! .edd file couldn't load texture: %s!\n", szTexName);
					gEngfuncs.COM_FreeFile(pFile);
					ClearDetailObjects();
					return;
				}

				psurfaces[j].texinfo->texture->width = pTexture->iWidth;
				psurfaces[j].texinfo->texture->height = pTexture->iHeight;
				psurfaces[j].texinfo->texture->gl_texturenum = pTexture->iIndex;
				strcpy(psurfaces[j].texinfo->texture->name, szTexName);
				memcpy(pMultiPass, psurfaces[j].texinfo->texture, sizeof(texture_t));
			}

			memcpy(&psurfaces[j].texinfo->flags, &pFile[iOffset], sizeof(int));
			iOffset += 4;
			memcpy(&psurfaces[j].texinfo->mipadjust, &pFile[iOffset], sizeof(float));
			iOffset += 4;
			memcpy(&psurfaces[j].texinfo->vecs, &pFile[iOffset], sizeof(float) * 8);
			iOffset += sizeof(float) * 8;

			memcpy(&psurfaces[j].texturemins, &pFile[iOffset], sizeof(short) * 2);
			iOffset += 4;
			memcpy(&psurfaces[j].extents, &pFile[iOffset], sizeof(short) * 2);
			iOffset += 4;
			memcpy(&psurfaces[j].light_s, &pFile[iOffset], sizeof(int));
			iOffset += 4;
			memcpy(&psurfaces[j].light_t, &pFile[iOffset], sizeof(int));
			iOffset += 4;
			memcpy(&psurfaces[j].flags, &pFile[iOffset], sizeof(int));
			iOffset += 4;

			int iXSize = (psurfaces[j].extents[0] >> 4) + 1;
			int iYSize = (psurfaces[j].extents[1] >> 4) + 1;
			int iSize = iXSize * iYSize;

			// Read lightmap
			psurfaces[j].samples = new color24[iSize];
			memset(psurfaces[j].samples, 0, sizeof(color24) * iSize);
			memcpy(psurfaces[j].samples, &pFile[iOffset], sizeof(color24) * iSize);
			iOffset += sizeof(color24) * iSize;

			// Read vertexes in
			memcpy(psurfaces[j].polys->verts, &pFile[iOffset], VERTEXSIZE * sizeof(float) * psurfaces[j].polys->numverts);
			iOffset += VERTEXSIZE * 4 * psurfaces[j].polys->numverts;
		}
	}
	gEngfuncs.COM_FreeFile(pFile);

	m_pDetailObjectSurfaces = new msurface_t[surfacesArray.size()];
	memcpy(m_pDetailObjectSurfaces, surfacesArray.data(), sizeof(msurface_t) * surfacesArray.size());

	//
	// Get leaf numbers
	//
	for (int i = 0; i < m_iNumDetailObjects; i++)
	{
		entextradata_t pTemp;
		memset(&pTemp, 0, sizeof(entextradata_t));

		pTemp.absmin = m_pDetailObjects[i].mins;
		pTemp.absmax = m_pDetailObjects[i].maxs;

		SV_FindTouchedLeafs(&pTemp, m_pWorld->nodes);

		memcpy(m_pDetailObjects[i].leafnums, pTemp.leafnums, sizeof(short) * MAX_ENT_LEAFS);
		m_pDetailObjects[i].numleafs = pTemp.num_leafs;
	}
}

/*
====================
CreateTextures

====================
*/
void CBSPRenderer::CreateTextures()
{
	//
	// Load flashlight texture
	//
	m_pFlashlightTextures[0] = gTextureLoader.LoadTexture("gfx/textures/flashlight.tga", FALSE, true, false, true);
	m_iNumFlashlightTextures++;

	if (m_pFlashlightTextures[0] == nullptr)
	{
		gEngfuncs.pfnClientCmd("escape\n");
		MessageBox(nullptr, "ERROR: Failed to load gfx/textures/flashlight.tga.\n\nPress Ok to quit the game.\n", "ERROR", MB_OK);
		exit(-1);
	}

	// ALWAYS Bind
	glBindTexture(GL_TEXTURE_2D, m_pFlashlightTextures[0]->iIndex);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	for (int i = 0; i < gTextureLoader.m_iNumTextureEntries; i++)
	{
		texentry_t* pEntry = &gTextureLoader.m_pTextureEntries[i];
		if (pEntry->strModel == "flashlight")
		{
			cl_texture_t* pTexture = gTextureLoader.LoadTexture("gfx/textures/" + pEntry->strTexture + ".tga", FALSE, true, false, true);
			if (pTexture != nullptr)
			{
				m_pFlashlightTextures[m_iNumFlashlightTextures] = pTexture;
				m_iNumFlashlightTextures++;

				glBindTexture(GL_TEXTURE_2D, pTexture->iIndex);
				glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			}
		}
	}

	//
	// Create spotlight attenuation texture.
	//
	color24 buf1[256];
	for (int i = 0; i < 256; i++)
	{
		float dist = (float)i;
		float att = (((dist * dist) / (256 * 256)) - 1) * -255;

		if (i == 255 || i == 0)
			att = 0;

		buf1[i].r = buf1[i].g = buf1[i].b = (unsigned char)att;
	}

	m_iAttenuation1DTexture = current_ext_texture_id;
	current_ext_texture_id++;

	glBindTexture(GL_TEXTURE_1D, m_iAttenuation1DTexture);
	glTexImage1D(GL_TEXTURE_1D, 0, 3, 256, 0, GL_RGB, GL_UNSIGNED_BYTE, buf1);
	glTexParameterf(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

	//
	// Create 3d attenuation texture for point lights
	//
	color24* buf2 = new color24[64 * 64 * 64];
	float f = (64 / 2) * (64 / 2);

	for (int x = 0; x < 64; x++)
	{
		for (int y = 0; y < 64; y++)
		{
			for (int z = 0; z < 64; z++)
			{
				Vector vec;
				vec[0] = (float)x - (64 / 2);
				vec[1] = (float)y - (64 / 2);
				vec[2] = (float)z - (64 / 2);
				float dist = vec.Length();
				if (dist > (64 / 2))
					dist = (64 / 2);

				float att;
				if (x == 0 || y == 0 || z == 0 || x == 64 - 1 || y == 64 - 1 || z == 64 - 1)
					att = 0;
				else
					att = (((dist * dist) / f) - 1) * -255;

				buf2[x * 64 * 64 + y * 64 + z].r = (unsigned char)(att);
				buf2[x * 64 * 64 + y * 64 + z].g = (unsigned char)(att);
				buf2[x * 64 * 64 + y * 64 + z].b = (unsigned char)(att);
			}
		}
	}

	m_iAtten3DPoint = current_ext_texture_id;
	current_ext_texture_id++;
	glBindTexture(GL_TEXTURE_3D, m_iAtten3DPoint);
	glTexImage3DEXT(GL_TEXTURE_3D, 0, 3, 64, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, buf2);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	delete[] buf2;

	//
	// Create color dummy texture
	//
	color24 buf3[16 * 16];

	for (int i = 0; i < 256; i++)
	{
		buf3[i].r = 127;
		buf3[i].g = 127;
		buf3[i].b = 255;
	}

	m_iLightDummy = current_ext_texture_id;
	current_ext_texture_id++;
	glBindTexture(GL_TEXTURE_2D, m_iLightDummy);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, 3, 16, 16, 0, GL_RGB, GL_UNSIGNED_BYTE, buf3);

	//
	// Copy over all world textures
	//
	for (int i = 0; i < m_pWorld->numtextures; i++)
	{
		if (m_pWorld->textures[i] == nullptr)
			continue;

		memcpy(&m_pNormalTextureList[m_iNumTextures], m_pWorld->textures[i], sizeof(texture_t));
		memcpy(&m_pMultiPassTextureList[m_iNumTextures], m_pWorld->textures[i], sizeof(texture_t));
		m_iNumTextures++;
	}

	// Relink animations
	for (int i = 0; i < m_iNumTextures; i++)
	{
		if (m_pNormalTextureList[i].anim_next != nullptr)
		{
			for (int j = 0; j < m_iNumTextures; j++)
			{
				if (strcmp(m_pNormalTextureList[j].name, m_pNormalTextureList[i].anim_next->name) == 0)
				{
					m_pNormalTextureList[i].anim_next = &m_pNormalTextureList[j];
					break;
				}
			}
		}
	}

	//
	// Fallback material textures
	//
	if (m_iDefaultNormalMap == 0u)
	{
		byte pFlatNormal[4] = {128, 128, 255, 255};
		byte pBlackGloss[4] = {0, 0, 0, 255};
		float flOne = 1.0f;

		m_iDefaultNormalMap = current_ext_texture_id;
		current_ext_texture_id++;
		glBindTexture(GL_TEXTURE_2D, m_iDefaultNormalMap);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pFlatNormal);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		m_iDefaultGlossMap = current_ext_texture_id;
		current_ext_texture_id++;
		glBindTexture(GL_TEXTURE_2D, m_iDefaultGlossMap);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pBlackGloss);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// Fully lit shadow maps, for lights that do not cast a shadow this frame
		if (m_bShadowSupport)
		{
			m_iDefaultShadowMap = current_ext_texture_id;
			current_ext_texture_id++;
			glBindTexture(GL_TEXTURE_2D, m_iDefaultShadowMap);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, 1, 1, 0, GL_DEPTH_COMPONENT, GL_FLOAT, &flOne);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC_ARB, GL_LEQUAL);
			glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_INTENSITY);
		}

		if (m_bCubeShadowSupport)
		{
			m_iDefaultShadowCube = current_ext_texture_id;
			current_ext_texture_id++;
			glBindTexture(GL_TEXTURE_CUBE_MAP, m_iDefaultShadowCube);

			for (int i = 0; i < 6; i++)
				glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT32, 1, 1, 0, GL_DEPTH_COMPONENT, GL_FLOAT, &flOne);

			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE_ARB, GL_NONE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);
		}
	}

}

/*
====================
LoadMaterials

====================
*/
void CBSPRenderer::LoadMaterials()
{
	m_mapMaterials.clear();

	// Look for gfx/textures/world/<texture>_normal and <texture>_gloss for every world
	for (int i = 0; i < m_pWorld->numtextures; i++)
	{
		texture_t* pTexture = m_pWorld->textures[i];

		if (pTexture == nullptr)
			continue;

		if (m_mapMaterials.find(pTexture->name) != m_mapMaterials.end())
			continue;

		const std::string strBase("gfx/textures/world/" + std::string(pTexture->name));

		const GLuint uiNormalMap = LoadMaterialTexture(strBase + "_normal");
		const GLuint uiGlossMap = LoadMaterialTexture(strBase + "_gloss");

		if (uiNormalMap != 0u || uiGlossMap != 0u)
			m_mapMaterials[pTexture->name] = Material(uiNormalMap, uiGlossMap);
	}

	if (!m_mapMaterials.empty())
		gEngfuncs.Con_DPrintf("BSP Renderer: loaded %i bump/gloss materials.\n", (int)m_mapMaterials.size());
}

/*
====================
LoadMaterialTexture

Loads a bump or gloss map into its own texture object. The shared texture loader keeps
everything in one big pool and reusing it for these made the world lightmaps go black,
so material maps live outside of it.
====================
*/
GLuint CBSPRenderer::LoadMaterialTexture(const std::string& strPath)
{
	// stb handles every format, so just try the usual extensions in order
	const char* szExtensions[] = {"dds", "tga", "png"};

	for (int i = 0; i < 3; i++)
	{
		const GLuint uiTexture = LoadMaterialFile(strPath + "." + szExtensions[i]);

		if (uiTexture != 0u)
			return uiTexture;
	}

	return 0u;
}

/*
====================
LoadMaterialFile

====================
*/
GLuint CBSPRenderer::LoadMaterialFile(const std::string& strPath)
{
	int iSize = 0;
	byte* pFile = (byte*)gEngfuncs.COM_LoadFile(strPath.c_str(), 5, &iSize);

	if (pFile == nullptr || iSize <= 0)
		return 0u;

	int iWidth = 0;
	int iHeight = 0;
	int iChannels = 0;

	// Flip like the rest of the renderer's textures so the bump maps line up with the
	// diffuse maps the engine loads
	stbi_set_flip_vertically_on_load(1);

	stbi_uc* pPixels = stbi_load_from_memory(pFile, iSize, &iWidth, &iHeight, &iChannels, 4);
	gEngfuncs.COM_FreeFile(pFile);

	if (pPixels == nullptr || iWidth <= 0 || iHeight <= 0)
		return 0u;

	const GLuint uiTexture = current_ext_texture_id;
	current_ext_texture_id++;

	glBindTexture(GL_TEXTURE_2D, uiTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, iWidth, iHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

	stbi_image_free(pPixels);

	return uiTexture;
}

/*
====================
FreeBuffer

====================
*/
void CBSPRenderer::FreeBuffer()
{
	if (m_uiBufferIndex != 0u)
	{
		glDeleteBuffersARB(1, &m_uiBufferIndex);
		m_uiBufferIndex = NULL;
	}

	if (m_pBufferData != nullptr)
	{
		delete[] m_pBufferData;
		m_pBufferData = nullptr;
	}

	if (m_pFacesExtraData != nullptr)
	{
		delete[] m_pFacesExtraData;
		m_pFacesExtraData = nullptr;
	}
}


/*
====================
GenerateVertexArray

====================
*/
void CBSPRenderer::GenerateVertexArray()
{
	int iNumFaces = 0;
	int iCurFace = 0;

	int iNumVerts = gPropManager.m_iNumTotalVerts;
	int iCurVert = gPropManager.m_iNumTotalVerts;

	// delete existing data
	FreeBuffer();

	msurface_t* surfaces = m_pWorld->surfaces;
	for (int i = 0; i < m_pWorld->numsurfaces; i++)
	{
		if ((surfaces[i].flags & SURF_DRAWSKY) != 0)
			continue;

		if (((surfaces[i].flags & SURF_DRAWTURB) == 0) && (surfaces[i].polys->next != nullptr))
			continue; // lets be sure

		for (glpoly_t* bp = surfaces[i].polys; bp != nullptr; bp = bp->next)
			iNumVerts += 3 + (bp->numverts - 3) * 3;

		iNumFaces++;
	}

	if (m_iNumDetailObjects != 0)
	{
		for (int i = 0; i < m_iNumDetailObjects; i++)
		{
			msurface_t* psurf = m_pDetailObjectSurfaces + m_pDetailObjects[i].firstsurface;
			for (int j = 0; j < m_pDetailObjects[i].numsurfaces; j++, psurf++)
			{
				iNumVerts += 3 + (psurf->polys->numverts - 3) * 3;
				iNumFaces++;
			}
		}
	}

	int nbPointers = m_pWorld->numsurfaces;
	if (m_iNumDetailObjects != 0)
		nbPointers += m_numDetailSurfaces;

	m_pSurfacePointersArray = new brushface_t*[nbPointers];
	for (int i = 0; i < iNumFaces; i++)
		m_pSurfacePointersArray[i] = nullptr;

	// Set array up
	m_pBufferData = new brushvertex_t[iNumVerts];
	memset(m_pBufferData, 0, sizeof(brushvertex_t) * iNumVerts);
	m_iTotalVertCount = iNumVerts;
	m_iTotalTriCount = iNumVerts / 3;

	// Copy over prop manager data
	memcpy(m_pBufferData, gPropManager.m_pVertexData, sizeof(brushvertex_t) * gPropManager.m_iNumTotalVerts);

	m_pFacesExtraData = new brushface_t[iNumFaces];
	memset(m_pFacesExtraData, 0, sizeof(brushface_t) * iNumFaces);
	m_iTotalFaceCount = iNumFaces;

	int pointerIndex = 0;
	for (int i = 0; i < m_pWorld->numsurfaces; i++, pointerIndex++)
	{
		if ((surfaces[i].flags & SURF_DRAWSKY) != 0)
			continue;

		glpoly_t* poly = surfaces[i].polys;

		if (poly->numverts < 3)
			continue;

		if (((surfaces[i].flags & SURF_DRAWTURB) == 0) && (poly->next != nullptr))
			continue; // lets be sure

		brushface_t* ext = &m_pFacesExtraData[iCurFace];
		VectorCopy(surfaces[i].texinfo->vecs[0], ext->s_tangent);
		VectorCopy(surfaces[i].texinfo->vecs[1], ext->t_tangent);
		VectorNormalize(ext->s_tangent);
		VectorNormalize(ext->t_tangent);
		VectorCopy(surfaces[i].plane->normal, ext->normal);
		ext->index = i;

		// Set ptr
		m_pSurfacePointersArray[pointerIndex] = ext;

		if ((surfaces[i].flags & SURF_PLANEBACK) != 0)
			VectorInverse(ext->normal);

		// Link up with renderlist textures
		for (int j = 0; j < m_iNumTextures; j++)
		{
			if (strcmp(m_pNormalTextureList[j].name, surfaces[i].texinfo->texture->name) == 0)
			{
				m_pSurfaces[ext->index].regtexture = &m_pNormalTextureList[j];
				m_pSurfaces[ext->index].mptexture = &m_pMultiPassTextureList[j];
				break;
			}
		}

		DetailTexture* dtex = nullptr;
		if (m_pSurfaces[ext->index].regtexture != nullptr)
		{
			if (m_pSurfaces[ext->index].regtexture->offsets[3] != 0u)
				dtex = &m_vectorDetailTextures[m_pSurfaces[ext->index].regtexture->offsets[2]];
		}

		// Bump and gloss maps for this surface, when the texture has a material
		float column = surfaces[i].lightmaptexturenum % LIGHTMAP_NUMROWS;
		float row = (surfaces[i].lightmaptexturenum / LIGHTMAP_NUMROWS) % LIGHTMAP_NUMCOLUMNS;

		ext->start_vertex = iCurVert;
		for (glpoly_t* bp = surfaces[i].polys; bp != nullptr; bp = bp->next)
		{
			brushvertex_t pVertexes[3];
			float* v = bp->verts[0];

			for (int j = 0; j < 3; j++, v += VERTEXSIZE)
			{
				pVertexes[j].pos[0] = v[0];
				pVertexes[j].pos[1] = v[1];
				pVertexes[j].pos[2] = v[2];
				pVertexes[j].texcoord[0] = v[3];
				pVertexes[j].texcoord[1] = v[4];
				pVertexes[j].lightmaptexcoord[0] = (v[5] + column) / LIGHTMAP_NUMCOLUMNS;
				pVertexes[j].lightmaptexcoord[1] = (v[6] + row) / LIGHTMAP_NUMROWS;
				pVertexes[j].normal[0] = ext->normal[0];
				pVertexes[j].normal[1] = ext->normal[1];
				pVertexes[j].normal[2] = ext->normal[2];

				if (dtex != nullptr)
				{
					pVertexes[j].detailtexcoord[0] = v[3] * dtex->xscale;
					pVertexes[j].detailtexcoord[1] = v[4] * dtex->yscale;
				}

				if (m_bSpecialFog)
				{
					if (pVertexes[j].pos.z < 0)
					{
						pVertexes[j].fogcoord = abs(pVertexes[j].pos.z / (m_pWorld->mins.z + 300));

						if (pVertexes[j].fogcoord > 1)
							pVertexes[j].fogcoord = 1;

						if (pVertexes[j].fogcoord < 0)
							pVertexes[j].fogcoord = 0;
					}
					else
					{
						pVertexes[j].fogcoord = abs(pVertexes[j].pos.z / (m_pWorld->maxs.z - 300));

						if (pVertexes[j].fogcoord > 1)
							pVertexes[j].fogcoord = 1;

						if (pVertexes[j].fogcoord < 0)
							pVertexes[j].fogcoord = 0;
					}

					pVertexes[j].fogcoord *= gHUD.m_pFogSettings.end;
				}
			}

			memcpy(&m_pBufferData[iCurVert], &pVertexes[0], sizeof(brushvertex_t));
			iCurVert++;
			memcpy(&m_pBufferData[iCurVert], &pVertexes[1], sizeof(brushvertex_t));
			iCurVert++;
			memcpy(&m_pBufferData[iCurVert], &pVertexes[2], sizeof(brushvertex_t));
			iCurVert++;

			for (int j = 0; j < (bp->numverts - 3); j++, v += VERTEXSIZE)
			{
				memcpy(&pVertexes[1], &pVertexes[2], sizeof(brushvertex_t));

				pVertexes[2].pos[0] = v[0];
				pVertexes[2].pos[1] = v[1];
				pVertexes[2].pos[2] = v[2];
				pVertexes[2].texcoord[0] = v[3];
				pVertexes[2].texcoord[1] = v[4];
				pVertexes[2].lightmaptexcoord[0] = (v[5] + column) / LIGHTMAP_NUMCOLUMNS;
				pVertexes[2].lightmaptexcoord[1] = (v[6] + row) / LIGHTMAP_NUMROWS;
				pVertexes[2].normal[0] = ext->normal[0];
				pVertexes[2].normal[1] = ext->normal[1];
				pVertexes[2].normal[2] = ext->normal[2];

				if (dtex != nullptr)
				{
					pVertexes[2].detailtexcoord[0] = v[3] * dtex->xscale;
					pVertexes[2].detailtexcoord[1] = v[4] * dtex->yscale;
				}

				if (m_bSpecialFog)
				{
					if (pVertexes[2].pos.z < 0)
					{
						pVertexes[2].fogcoord = abs(pVertexes[2].pos.z / (m_pWorld->mins.z + 300));

						if (pVertexes[2].fogcoord > 1)
							pVertexes[2].fogcoord = 1;

						if (pVertexes[2].fogcoord < 0)
							pVertexes[2].fogcoord = 0;
					}
					else
					{
						pVertexes[2].fogcoord = abs(pVertexes[2].pos.z / (m_pWorld->maxs.z - 300));

						if (pVertexes[2].fogcoord > 1)
							pVertexes[2].fogcoord = 1;

						if (pVertexes[2].fogcoord < 0)
							pVertexes[2].fogcoord = 0;
					}

					pVertexes[2].fogcoord *= gHUD.m_pFogSettings.end;
				}

				memcpy(&m_pBufferData[iCurVert], &pVertexes[0], sizeof(brushvertex_t));
				iCurVert++;
				memcpy(&m_pBufferData[iCurVert], &pVertexes[1], sizeof(brushvertex_t));
				iCurVert++;
				memcpy(&m_pBufferData[iCurVert], &pVertexes[2], sizeof(brushvertex_t));
				iCurVert++;
			}
		}
		ext->num_vertexes = iCurVert - ext->start_vertex;
		iCurFace++;
	}

	if (m_iNumDetailObjects != 0)
	{
		int iCounter = 0;
		for (int i = 0; i < m_iNumDetailObjects; i++, pointerIndex++)
		{
			detailobject_t* pObject = &m_pDetailObjects[i];
			for (int j = 0; j < pObject->numsurfaces; j++)
			{
				msurface_t* psurf = m_pDetailObjectSurfaces + pObject->firstsurface;
				glpoly_t* poly = psurf->polys;

				if (poly->numverts < 3)
					continue;

				brushface_t* ext = &m_pFacesExtraData[iCurFace];
				VectorCopy(psurf->texinfo->vecs[0], ext->s_tangent);
				VectorCopy(psurf->texinfo->vecs[1], ext->t_tangent);
				VectorNormalize(ext->s_tangent);
				VectorNormalize(ext->t_tangent);
				VectorCopy(psurf->plane->normal, ext->normal);
				ext->index = m_pWorld->numsurfaces + iCounter;
				iCounter++;

				// Set ptr
				m_pSurfacePointersArray[pointerIndex] = ext;

				if ((psurf->flags & SURF_PLANEBACK) != 0)
					VectorInverse(ext->normal);

				// Link up with renderlist textures
				for (int k = 0; k < m_iNumTextures; k++)
				{
					if (strcmp(m_pNormalTextureList[k].name, psurf->texinfo->texture->name) == 0)
					{
						m_pSurfaces[ext->index].regtexture = &m_pNormalTextureList[k];
						m_pSurfaces[ext->index].mptexture = &m_pMultiPassTextureList[k];
						break;
					}
				}

				DetailTexture* dtex = nullptr;
				if (m_pSurfaces[ext->index].regtexture != nullptr)
				{
					if (m_pSurfaces[ext->index].regtexture->offsets[3] != 0u)
						dtex = &m_vectorDetailTextures[m_pSurfaces[ext->index].regtexture->offsets[2]];
				}

				float column = psurf->lightmaptexturenum % LIGHTMAP_NUMROWS;
				float row = (psurf->lightmaptexturenum / LIGHTMAP_NUMROWS) % LIGHTMAP_NUMCOLUMNS;

				ext->start_vertex = iCurVert;
				for (glpoly_t* bp = psurf->polys; bp != nullptr; bp = bp->next)
				{
					brushvertex_t pVertexes[3];
					float* v = bp->verts[0];

					for (int k = 0; k < 3; k++, v += VERTEXSIZE)
					{
						pVertexes[k].pos[0] = v[0];
						pVertexes[k].pos[1] = v[1];
						pVertexes[k].pos[2] = v[2];
						pVertexes[k].texcoord[0] = v[3];
						pVertexes[k].texcoord[1] = v[4];
						pVertexes[k].lightmaptexcoord[0] = (v[5] + column) / LIGHTMAP_NUMCOLUMNS;
						pVertexes[k].lightmaptexcoord[1] = (v[6] + row) / LIGHTMAP_NUMROWS;
						pVertexes[k].normal[0] = ext->normal[0];
						pVertexes[k].normal[1] = ext->normal[1];
						pVertexes[k].normal[2] = ext->normal[2];

						if (dtex != nullptr)
						{
							pVertexes[k].detailtexcoord[0] = v[3] * dtex->xscale;
							pVertexes[k].detailtexcoord[1] = v[4] * dtex->yscale;
						}

						if (m_bSpecialFog)
						{
							if (pVertexes[k].pos.z < 0)
							{
								pVertexes[k].fogcoord = abs(pVertexes[k].pos.z / (m_pWorld->mins.z + 300));

								if (pVertexes[k].fogcoord > 1)
									pVertexes[k].fogcoord = 1;

								if (pVertexes[k].fogcoord < 0)
									pVertexes[k].fogcoord = 0;
							}
							else
							{
								pVertexes[k].fogcoord = abs(pVertexes[k].pos.z / (m_pWorld->maxs.z - 300));

								if (pVertexes[k].fogcoord > 1)
									pVertexes[k].fogcoord = 1;

								if (pVertexes[k].fogcoord < 0)
									pVertexes[k].fogcoord = 0;
							}

							pVertexes[k].fogcoord *= gHUD.m_pFogSettings.end;
						}
					}

					memcpy(&m_pBufferData[iCurVert], &pVertexes[0], sizeof(brushvertex_t));
					iCurVert++;
					memcpy(&m_pBufferData[iCurVert], &pVertexes[1], sizeof(brushvertex_t));
					iCurVert++;
					memcpy(&m_pBufferData[iCurVert], &pVertexes[2], sizeof(brushvertex_t));
					iCurVert++;

					for (int k = 0; k < (bp->numverts - 3); k++, v += VERTEXSIZE)
					{
						memcpy(&pVertexes[1], &pVertexes[2], sizeof(brushvertex_t));

						pVertexes[2].pos[0] = v[0];
						pVertexes[2].pos[1] = v[1];
						pVertexes[2].pos[2] = v[2];
						pVertexes[2].texcoord[0] = v[3];
						pVertexes[2].texcoord[1] = v[4];
						pVertexes[2].lightmaptexcoord[0] = (v[5] + column) / LIGHTMAP_NUMCOLUMNS;
						pVertexes[2].lightmaptexcoord[1] = (v[6] + row) / LIGHTMAP_NUMROWS;
						pVertexes[2].normal[0] = ext->normal[0];
						pVertexes[2].normal[1] = ext->normal[1];
						pVertexes[2].normal[2] = ext->normal[2];

						if (dtex != nullptr)
						{
							pVertexes[2].detailtexcoord[0] = v[3] * dtex->xscale;
							pVertexes[2].detailtexcoord[1] = v[4] * dtex->yscale;
						}

						if (m_bSpecialFog)
						{
							if (pVertexes[2].pos.z < 0)
							{
								pVertexes[2].fogcoord = abs(pVertexes[2].pos.z / (m_pWorld->mins.z + 300));

								if (pVertexes[2].fogcoord > 1)
									pVertexes[2].fogcoord = 1;

								if (pVertexes[2].fogcoord < 0)
									pVertexes[2].fogcoord = 0;
							}
							else
							{
								pVertexes[2].fogcoord = abs(pVertexes[2].pos.z / (m_pWorld->maxs.z - 300));

								if (pVertexes[2].fogcoord > 1)
									pVertexes[2].fogcoord = 1;

								if (pVertexes[2].fogcoord < 0)
									pVertexes[2].fogcoord = 0;
							}

							pVertexes[2].fogcoord *= gHUD.m_pFogSettings.end;
						}

						memcpy(&m_pBufferData[iCurVert], &pVertexes[0], sizeof(brushvertex_t));
						iCurVert++;
						memcpy(&m_pBufferData[iCurVert], &pVertexes[1], sizeof(brushvertex_t));
						iCurVert++;
						memcpy(&m_pBufferData[iCurVert], &pVertexes[2], sizeof(brushvertex_t));
						iCurVert++;
					}
				}
				ext->num_vertexes = iCurVert - ext->start_vertex;
				iCurFace++;
			}
		}
	}

	glGenBuffersARB(1, &m_uiBufferIndex);
	glBindBufferARB(GL_ARRAY_BUFFER_ARB, m_uiBufferIndex);
	glBufferDataARB(GL_ARRAY_BUFFER_ARB, sizeof(brushvertex_t) * iNumVerts, m_pBufferData, GL_STATIC_DRAW_ARB);
	glBindBufferARB(GL_ARRAY_BUFFER_ARB, NULL);
};

/*
====================
EnableVertexArray

====================
*/
void CBSPRenderer::EnableVertexArray()
{
	glEnableClientState(GL_VERTEX_ARRAY);

	if (m_bSpecialFog)
	{
		glEnableClientState(GL_FOG_COORD_ARRAY);
		glFogi(GL_FOG_COORDINATE_SOURCE_EXT, GL_FOG_COORDINATE_EXT);
	}
};

/*
====================
DisableVertexArray

====================
*/
void CBSPRenderer::DisableVertexArray()
{
	glDisableClientState(GL_VERTEX_ARRAY);
	if (m_bSpecialFog)
	{
		glDisableClientState(GL_FOG_COORD_ARRAY);
		glFogi(GL_FOG_COORDINATE_SOURCE_EXT, GL_FRAGMENT_DEPTH_EXT);
	}

	SetTexPointer(0, TC_OFF);
	SetTexPointer(1, TC_OFF);
	SetTexPointer(2, TC_OFF);
	SetTexPointer(3, TC_OFF);

	// 2010-09-30 -- Not setting this caused problems with Steam HL
	glClientActiveTextureARB(GL_TEXTURE0_ARB);
};

/*
====================
SetTexPointer

====================
*/
void CBSPRenderer::SetTexPointer(int unitnum, int tc)
{
	if (unitnum >= m_iTUSupport)
		return;

	if (m_iTexPointer[unitnum] == tc)
		return;

	glClientActiveTextureARB(unitnum + GL_TEXTURE0_ARB);

	switch (tc)
	{
	case TC_OFF:
		glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		break;

	case TC_TEXTURE:
		glTexCoordPointer(2, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, texcoord));
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		break;

	case TC_DETAIL_TEXTURE:
		glTexCoordPointer(2, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, detailtexcoord));
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		break;

	case TC_LIGHTMAP:
		glTexCoordPointer(2, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, lightmaptexcoord));
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		break;

	case TC_VERTEX_POSITION:
		glTexCoordPointer(3, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, pos));
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		break;
	}

	m_iTexPointer[unitnum] = tc;
}

/*
====================
ResetRenderer

====================
*/
void CBSPRenderer::ResetRenderer()
{
	for (int i = 0; i < 3; i++)
	{
		glActiveTextureARB(GL_TEXTURE0_ARB + i);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		glDisable(GL_TEXTURE_2D);
	}

	glActiveTextureARB(GL_TEXTURE0_ARB);
	glEnable(GL_TEXTURE_2D);

	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);

	glColor4f(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
}

/*
====================
ResetCache

====================
*/
void CBSPRenderer::ResetCache()
{
	for (int i = 0; i < 3; i++)
		m_uiCurrentBinds[i] = 0;

	for (int i = 0; i < 4; i++)
	{
		m_iEnvStates[i] = ENVSTATE_NOSTATE;
		m_iTexPointer[i] = TC_NOSTATE;
	}
}

/*
====================
HasDynLights

====================
*/
bool CBSPRenderer::HasDynLights()
{
	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	if (m_pCurrentEntity->curstate.renderfx == 70)
		return false;

	if (IsEntityTransparent(m_pCurrentEntity) != 0)
		return false;

	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return false;

	if (m_pCvarDynamic->value < 1)
		return false;

	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die >= time && (dl->radius != 0.0f))
			return true;
	}

	return false;
};

/*
====================
PrepareRenderer

====================
*/
void CBSPRenderer::PrepareRenderer()
{
	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);

	m_bSecondPassNeeded = HasDynLights();

	ResetCache();
	SetTexPointer(0, TC_LIGHTMAP);
	SetTexPointer(1, TC_TEXTURE);
	SetTexPointer(2, TC_DETAIL_TEXTURE);

	// clear all chains
	for (int i = 0; i < m_iNumTextures; i++)
	{
		m_pNormalTextureList[i].texturechain = nullptr;
		m_pMultiPassTextureList[i].texturechain = nullptr;
	}
};

/*
====================
DrawNormalTriangles

====================
*/
void CBSPRenderer::DrawNormalTriangles()
{
	if (!m_bCanDraw)
		return;

	// Disable water fog, it's just black anyway
	if (glIsEnabled(GL_FOG) != 0u)
		glDisable(GL_FOG);

	// Set up view leaf
	if (m_pViewLeaf->contents != CONTENTS_SOLID)
		m_iVisFrame = m_pViewLeaf->visframe;
	else
		m_iVisFrame = -2;

	R_SaveGLStates();
	RenderFog();

	DrawSky();
	DrawWorld();
	R_RestoreGLStates();

	// So it's called only once
	m_bCanDraw = false;
};


/*
====================
DrawTransparentTriangles

====================
*/
void CBSPRenderer::DrawTransparentTriangles()
{
	if (m_pCvarDrawWorld->value == 0.0f)
		return;

	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);

	ResetRenderer();
	EnableVertexArray();

	if (g_StudioRenderer.m_pCvarDrawEntities->value >= 1)
	{
		for (int i = 0; i < m_iNumRenderEntities; i++)
		{
			if ((IsEntityTransparent(m_pRenderEntities[i]) != 0) && m_pRenderEntities[i]->curstate.renderfx != 70)
				DrawBrushModel(m_pRenderEntities[i], false);
		}
	}

	ResetRenderer();
	DrawDecals();

	DisableVertexArray();
	ResetRenderer();
};

/*
====================
DrawWorld

====================
*/
void CBSPRenderer::DrawWorld()
{
	// Restore mins/maxs
	RestoreWorldDrawing();

	if (m_pCvarDrawWorld->value == 0.0f)
		return;

	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);
	m_vVecToEyes = m_vRenderOrigin;

	// Materials must exist even on frames where no light pass ran
	if (!m_bMaterialsLoaded)
	{
		LoadMaterials();
		m_bMaterialsLoaded = true;
	}

	EnableVertexArray();
	PrepareRenderer();
	RecursiveWorldNode(m_pWorld->nodes);

	// Draw all static entities
	for (int i = 0; i < m_iNumRenderEntities; i++)
	{
		if ((m_pRenderEntities[i]->curstate.renderfx != 70) && (IsEntityMoved(m_pRenderEntities[i]) == 0) && (IsEntityTransparent(m_pRenderEntities[i]) == 0))
			DrawBrushModel(m_pRenderEntities[i], true);
	}

	// Our first world draw already composites lightmap and texture with the bump applied,
	// so the fixed function lightmap pass and the texture multiply pass are both skipped
	// for the world. The light pass then adds its own light on top.
	const bool bWorldFirstPass = DrawWorldFirstPass();

	if (!bWorldFirstPass)
		RenderFirstPass();

	DrawDynamicLightsForWorld();

	if (!bWorldFirstPass)
		RenderFinalPasses();

	// Now render moved entities seperately each
	for (int i = 0; i < m_iNumRenderEntities; i++)
	{
		if (m_pRenderEntities[i]->curstate.renderfx != 70 && (IsEntityMoved(m_pRenderEntities[i]) != 0) && (IsEntityTransparent(m_pRenderEntities[i]) == 0))
			DrawBrushModel(m_pRenderEntities[i], false);
	}

	if (m_iNumDetailObjects > 0)
	{
		// Draw detail objects
		PrepareRenderer();
		DrawDetails();
		RenderFirstPass(true);
		DrawDynamicLightsForDetails();
		RenderFinalPasses(true);
	}

	DisableVertexArray();
	ResetRenderer();

	// clear texture chains
	for (int i = 0; i < m_iNumTextures; i++)
	{
		m_pNormalTextureList[i].texturechain = nullptr;
		m_pMultiPassTextureList[i].texturechain = nullptr;
	}
};

/*
====================
DrawDetails

====================
*/
void CBSPRenderer::DrawDetails()
{
	if (m_iNumDetailObjects == 0)
		return;

	m_vVecToEyes = m_vRenderOrigin;
	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);

	detailobject_t* pCurObject = m_pDetailObjects;
	for (int i = 0; i < m_iNumDetailObjects; i++, pCurObject++)
	{
		int j = 0;
		for (j = 0; j < pCurObject->numleafs; j++)
			if ((m_pPVS[pCurObject->leafnums[j] >> 3] & (1 << (pCurObject->leafnums[j] & 7))) != 0)
				break;

		if (j == pCurObject->numleafs)
			continue;

		if (gHUD.viewFrustum.CullBox(pCurObject->mins, pCurObject->maxs))
			continue;

		if (!m_bShaderSupport || m_pCvarWorldShaders->value < 1)
		{
			float time = gEngfuncs.GetClientTime();
			cl_dlight_t* dl = m_pDynLights;

			for (int j = 0; j < MAX_DYNLIGHTS; j++)
			{
				if (dl[j].die < time || (dl[j].radius == 0.0f))
					continue;

				m_pCurrentDynLight = &dl[j];
				m_vCurDLightOrigin = m_pCurrentDynLight->origin;

				if (m_pCurrentDynLight->cone_size != 0.0f)
				{
					if (m_pCurrentDynLight->frustum.CullBox(pCurObject->mins, pCurObject->maxs))
						continue;
				}
				else
				{
					SetDynLightBBox();
					if (CullDynLightBBox(pCurObject->mins, pCurObject->maxs) != 0)
						continue;
				}

				for (int k = 0; k < pCurObject->numsurfaces; k++)
				{
					msurface_t* psurf = m_pDetailObjectSurfaces + pCurObject->firstsurface + k;
					if (psurf->dlightframe != m_iFrameCount)
					{
						psurf->dlightbits = 0;
						psurf->dlightframe = m_iFrameCount;
					}
					psurf->dlightbits |= 1 << j;
				}
			}
		}

		bool bDynLit = DynamicLighted(pCurObject->mins, pCurObject->maxs);
		pCurObject->visframe = m_iFrameCount; // For dynlights
		msurface_t* psurf = m_pDetailObjectSurfaces + pCurObject->firstsurface;
		for (int j = 0; j < pCurObject->numsurfaces; j++, psurf++)
		{
			float dot;
			mplane_t* pplane = psurf->plane;
			SSEDotProductSub(&dot, &m_vVecToEyes, &pplane->normal, &pplane->dist);

			if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) ||
				(((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
			{
				SurfaceToChain(m_pDetailObjectSurfaces, psurf, bDynLit);
				psurf->visframe = m_iFrameCount;
			}
		}
	}
}

/*
====================
RenderFirstPass

====================
*/
void CBSPRenderer::RenderFirstPass(bool bSecond)
{
	msurface_t* psurfbase = nullptr;
	if (bSecond)
	{
		Bind2DTexture(GL_TEXTURE0_ARB, m_iDetailLightmapIndex);
		psurfbase = m_pDetailObjectSurfaces;
	}
	else
	{
		Bind2DTexture(GL_TEXTURE0_ARB, m_iEngineLightmapIndex);
		psurfbase = m_pWorld->surfaces;
	}

	// Render normal ones first
	for (int i = 0; i < m_iNumTextures; i++)
	{
		texture_t* pTexture = TextureAnimation(&m_pNormalTextureList[i], m_pCurrentEntity->curstate.frame);
		msurface_t* psurface = m_pNormalTextureList[i].texturechain;

		// Nothing to draw
		if (psurface == nullptr)
			continue;

		if ((pTexture->offsets[3] != 0u) && m_pCvarDetailTextures->value >= 1)
		{
			SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_MUL_X2, ENVSTATE_MUL_X2);
			Bind2DTexture(GL_TEXTURE1_ARB, pTexture->gl_texturenum);
			Bind2DTexture(GL_TEXTURE2_ARB, pTexture->offsets[3]);
		}
		else
		{
			SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_MUL_X2);
			Bind2DTexture(GL_TEXTURE1_ARB, pTexture->gl_texturenum);
		}

		if (pTexture->name[0] == '{')
		{
			glEnable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0.5);
		}

		if (((m_pCurrentEntity->curstate.effects & FL_CONVEYOR) != 0) && (FranUtils::StringUtils::HasInsensitiveSubstring(pTexture->name, "scroll")))
		{
			while (psurface != nullptr)
			{
				DrawScrollingPoly(psurfbase, psurface);
				psurface = psurface->texturechain;
				m_iWorldPolyCounter++;
			}
		}
		else
		{
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
				m_iWorldPolyCounter++;
			}
		}

		if (pTexture->name[0] == '{')
		{
			glDisable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0);
		}

		if (m_pCvarWireFrame->value >= 1)
		{
			SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			glLineWidth(1);

			if (m_pCvarWireFrame->value >= 2)
				glDisable(GL_DEPTH_TEST);

			if (gHUD.m_pFogSettings.active)
				glDisable(GL_FOG);

			if (m_pCurrentEntity->index == 0)
				glColor4f(GL_ONE, GL_ZERO, GL_ZERO, GL_ONE);
			else
				glColor4f(GL_ONE, GL_ZERO, GL_ONE, GL_ONE);

			psurface = pTexture->texturechain;
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
			}

			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			if (m_pCvarWireFrame->value >= 2)
				glEnable(GL_DEPTH_TEST);

			if (gHUD.m_pFogSettings.active)
				glEnable(GL_FOG);

			glColor4f(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
		}
	}

	if (gHUD.m_pFogSettings.active)
		glDisable(GL_FOG);

	// Render lightmaps only now
	for (int i = 0; i < m_iNumTextures; i++)
	{
		texture_t* pTexture = &m_pMultiPassTextureList[i];
		msurface_t* psurface = m_pMultiPassTextureList[i].texturechain;

		// Nothing to draw
		if (psurface == nullptr)
			continue;

		if (pTexture->name[0] == '{')
		{
			glEnable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0.5);

			glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
			SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_REPLACE);
			Bind2DTexture(GL_TEXTURE1_ARB, pTexture->gl_texturenum);
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
			}

			glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
			glDepthFunc(GL_EQUAL);
			SetTexEnvs(ENVSTATE_REPLACE);

			psurface = pTexture->texturechain;
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
			}
			glDepthFunc(GL_LEQUAL);
			m_iWorldPolyCounter++;

			glDisable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0);
		}
		else
		{
			SetTexEnvs(ENVSTATE_REPLACE);
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
				m_iWorldPolyCounter++;
			}
		}
	}

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);
}

/*
====================
RenderFinalPasses

====================
*/
void CBSPRenderer::RenderFinalPasses(bool bSecond)
{
	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return;

	if (!m_bSecondPassNeeded)
		return;

	if (m_pCvarDynamic->value == 2)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	if (gHUD.m_pFogSettings.active)
		glDisable(GL_FOG);

	msurface_t* psurfbase = nullptr;
	if (bSecond)
		psurfbase = m_pDetailObjectSurfaces;
	else
		psurfbase = m_pWorld->surfaces;

	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_EQUAL);
	glBlendFunc(GL_DST_COLOR, GL_SRC_COLOR);

	SetTexPointer(0, TC_TEXTURE);
	SetTexPointer(1, TC_DETAIL_TEXTURE);

	for (int i = 0; i < m_iNumTextures; i++)
	{
		texture_t* pTexture = TextureAnimation(&m_pNormalTextureList[i], m_pCurrentEntity->curstate.frame);
		msurface_t* psurface = m_pMultiPassTextureList[i].texturechain;

		if (psurface == nullptr)
			continue;

		if ((pTexture->offsets[3] != 0u) && (m_pCvarDetailTextures->value != 0.0f))
		{
			// has detail texture
			SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_MUL_X2);
			Bind2DTexture(GL_TEXTURE0_ARB, pTexture->gl_texturenum);
			Bind2DTexture(GL_TEXTURE1_ARB, pTexture->offsets[3]);
		}
		else
		{
			SetTexEnvs(ENVSTATE_REPLACE);
			Bind2DTexture(GL_TEXTURE0_ARB, pTexture->gl_texturenum);
		}

		if (((m_pCurrentEntity->curstate.effects & FL_CONVEYOR) != 0) && (FranUtils::StringUtils::HasInsensitiveSubstring(pTexture->name, "scroll")))
		{
			while (psurface != nullptr)
			{
				DrawScrollingPoly(psurfbase, psurface);
				psurface = psurface->texturechain;
			}
		}
		else
		{
			while (psurface != nullptr)
			{
				DrawPolyFromArray(psurfbase, psurface);
				psurface = psurface->texturechain;
			}
		}
	}

	if (gHUD.m_pFogSettings.active)
	{
		m_fogShader.Bind();
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		for (int i = 0; i < m_iNumTextures; i++)
		{
			msurface_t* s = m_pMultiPassTextureList[i].texturechain;
			while (s != nullptr)
			{
				DrawPolyFromArray(psurfbase, s);
				msurface_t* next = s->texturechain;
				s = next;
			}
		}

		CGLSLShader::Unbind();
	}

	SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);

	SetTexPointer(0, TC_OFF);
	SetTexPointer(1, TC_OFF);
	SetTexPointer(2, TC_OFF);
	SetTexPointer(3, TC_OFF);

	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);

	if (m_pCvarWireFrame->value >= 1)
	{
		glColor4f(1, 1, 1, 1);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glColor4f(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
		glLineWidth(1);

		if (m_pCvarWireFrame->value >= 2)
			glDisable(GL_DEPTH_TEST);

		for (int i = 0; i < m_iNumTextures; i++)
		{
			msurface_t* s = m_pMultiPassTextureList[i].texturechain;
			while (s != nullptr)
			{
				DrawPolyFromArray(psurfbase, s);
				msurface_t* next = s->texturechain;
				s = next;
			}
		}
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);
}

/*
====================
RecursiveWorldNode

====================
*/
void CBSPRenderer::RecursiveWorldNode(mnode_t* node)
{
	int c, side;
	mplane_t* plane;
	msurface_t *surf, **mark;
	mleaf_t* pleaf;
	float dot;

	if (node->contents == CONTENTS_SOLID)
		return; // solid

	if (node->visframe != m_iVisFrame && m_iVisFrame != -2)
		return;

	if (gHUD.viewFrustum.CullBox(node->minmaxs, node->minmaxs + 3))
		return;

	// if a leaf node, draw stuff
	if (node->contents < 0)
	{
		pleaf = (mleaf_t*)node;
		mark = pleaf->firstmarksurface;
		c = pleaf->nummarksurfaces;

		if (c != 0)
		{
			do
			{
				(*mark)->visframe = m_iFrameCount;
				mark++;
			} while (--c != 0);
		}
		return;
	}

	// node is just a decision point, so go down the apropriate sides
	// find which side of the node we are on
	plane = node->plane;
	switch (plane->type)
	{
	case PLANE_X:
		dot = m_vRenderOrigin[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = m_vRenderOrigin[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = m_vRenderOrigin[2] - plane->dist;
		break;
	default:
		SSEDotProductSub(&dot, &m_vRenderOrigin, &plane->normal, &plane->dist);
		break;
	}

	if (dot >= 0)
		side = 0;
	else
		side = 1;

	// recurse down the children, front side first
	RecursiveWorldNode(node->children[side]);

	// draw stuff
	c = node->numsurfaces;
	if (c != 0)
	{
		bool bIsLit = DynamicLighted(node->minmaxs, node->minmaxs + 3);
		surf = m_pWorld->surfaces + node->firstsurface;

		if (dot < 0 - BACKFACE_EPSILON)
			side = SURF_PLANEBACK;
		else if (dot > BACKFACE_EPSILON)
			side = 0;

		for (int i = 0; i < node->numsurfaces; i++, surf++)
		{
			if (surf->visframe != m_iFrameCount)
				continue;

			// don't backface underwater surfaces, because they warp
			if (((surf->flags & SURF_UNDERWATER) == 0) && (((dot < 0) ^ !((surf->flags & SURF_PLANEBACK) == 0)) != 0))
				continue; // wrong side

			if ((surf->flags & SURF_DRAWSKY) != 0)
				continue;

			if ((surf->flags & SURF_DRAWTURB) != 0)
				EmitWaterPolys(surf);
			else
				SurfaceToChain(m_pWorld->surfaces, surf, bIsLit);

			m_iWorldPolyCounter++;
		}
	}

	// recurse down the back side
	RecursiveWorldNode(node->children[side == 0]);
};

/*
====================
MarkBrushFaces

====================
*/
void CBSPRenderer::MarkBrushFaces(Vector mins, Vector maxs)
{
	if (m_bShaderSupport && m_pCvarWorldShaders->value >= 1)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	cl_dlight_t* dl = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die <= gEngfuncs.GetClientTime() || (dl->radius == 0.0f))
			continue;

		m_pCurrentDynLight = dl;
		VectorCopy(dl->origin, m_vCurDLightOrigin);
		SetDynLightBBox();

		if (CullDynLightBBox(mins, maxs) != 0)
			continue;

		model_t* pmodel = m_pCurrentEntity->model;
		msurface_t* psurf = &pmodel->surfaces[pmodel->firstmodelsurface];
		for (int j = 0; j < pmodel->nummodelsurfaces; j++, psurf++)
		{
			if (psurf->dlightframe != m_iFrameCount)
			{
				psurf->dlightbits = 0;
				psurf->dlightframe = m_iFrameCount;
			}
			psurf->dlightbits |= 1 << i;
		}
	}
}


/*
====================
DrawBrushModel

====================
*/
void CBSPRenderer::DrawBrushModel(cl_entity_t* pEntity, bool bStatic)
{
	Vector mins, maxs;
	int i;
	msurface_t* psurf;
	float dot;
	mplane_t* pplane;
	Vector trans;
	Vector rorigin;
	bool bRotated = false;

	m_pCurrentEntity = pEntity;
	model_t* pModel = m_pCurrentEntity->model;

	if (m_pCurrentEntity->model == m_pWorld || m_pCurrentEntity->model->type != mod_brush)
		return;

	if (m_pCurrentEntity->curstate.rendermode != NULL && m_pCurrentEntity->curstate.renderamt == NULL)
		return;

	if ((m_pCurrentEntity->angles[0] != 0.0f) || (m_pCurrentEntity->angles[1] != 0.0f) || (m_pCurrentEntity->angles[2] != 0.0f))
	{
		bRotated = true;
		for (i = 0; i < 3; i++)
		{
			mins[i] = m_pCurrentEntity->origin[i] - pModel->radius;
			maxs[i] = m_pCurrentEntity->origin[i] + pModel->radius;
		}
	}
	else
	{
		mins = m_pCurrentEntity->origin + pModel->mins;
		maxs = m_pCurrentEntity->origin + pModel->maxs;
	}

	if (m_pCurrentEntity->curstate.renderfx == 70)
	{
		if (m_fSkySpeed == 0.0f)
		{
			trans = (m_pCurrentEntity->origin - m_vSkyOrigin) + m_vRenderOrigin;
			m_vVecToEyes = m_vSkyOrigin - m_pCurrentEntity->origin;
		}
		else
		{
			trans = (m_pCurrentEntity->origin - m_vSkyOrigin) + m_vRenderOrigin;
			trans = trans - (m_vRenderOrigin - m_vSkyWorldOrigin) / m_fSkySpeed;
			Vector vSkyOrigin = m_vSkyOrigin + (m_vRenderOrigin - m_vSkyWorldOrigin) / m_fSkySpeed;
			m_vVecToEyes = vSkyOrigin - m_pCurrentEntity->origin;
		}
	}
	else
	{
		if (gHUD.viewFrustum.CullBox(mins, maxs))
			return;

		m_vVecToEyes = m_vRenderOrigin - m_pCurrentEntity->origin;
	}

	if (bRotated)
	{
		Vector temp;
		Vector forward, right, up;

		temp = m_vVecToEyes;
		AngleVectors(m_pCurrentEntity->angles, forward, right, up);
		DotProductSSE(&m_vVecToEyes[0], temp, forward);
		DotProductSSE(&m_vVecToEyes[1], temp, right);
		DotProductSSE(&m_vVecToEyes[2], temp, up);
		m_vVecToEyes[1] = -m_vVecToEyes[1];
	}

	if (m_pCurrentEntity->curstate.renderfx == 70)
	{
		VectorCopy(m_pCurrentEntity->origin, rorigin);
		VectorCopy(trans, m_pCurrentEntity->origin);
	}

	if (!bStatic)
	{
		glPushMatrix();
		m_pCurrentEntity->angles[0] = -m_pCurrentEntity->angles[0];
		R_RotateForEntity(m_pCurrentEntity);
		m_pCurrentEntity->angles[0] = -m_pCurrentEntity->angles[0];

		if (m_pCurrentEntity->curstate.renderfx == 70)
			VectorCopy(rorigin, m_pCurrentEntity->origin);

		//
		// draw polys
		//
		PrepareRenderer();
	}

	// Mark any possible lit surfaces
	MarkBrushFaces(mins, maxs);

	if (m_pCurrentEntity->curstate.rendermode == kRenderTransAdd)
	{
		glDepthMask(GL_FALSE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);

		float alpha = 1.0 - (float)m_pCurrentEntity->curstate.renderamt / 255.0;
		glColor4f(1, 1, 1, alpha);
	}
	else if (m_pCurrentEntity->curstate.rendermode == kRenderTransTexture)
	{
		glDepthMask(GL_FALSE);
		glEnable(GL_BLEND);

		float alpha = (float)m_pCurrentEntity->curstate.renderamt / 255.0;

		if (glBlendColor != nullptr)
		{
			glBlendColor(1, 1, 1, alpha);
			glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
			glColor4f(1, 1, 1, 1);
		}
		else
		{
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glColor4f(1, 1, 1, alpha);
		}
	}
	else if (m_pCurrentEntity->curstate.rendermode == kRenderTransColor)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		float alpha = (float)m_pCurrentEntity->curstate.renderamt / 255.0;
		float r = (float)m_pCurrentEntity->curstate.rendercolor.r / 255.0;
		float g = (float)m_pCurrentEntity->curstate.rendercolor.g / 255.0;
		float b = (float)m_pCurrentEntity->curstate.rendercolor.b / 255.0;
		glColor4f(r, g, b, alpha);
	}

	bool bIsLit = DynamicLighted(mins, maxs);
	psurf = &m_pWorld->surfaces[pModel->firstmodelsurface];
	for (i = 0; i < pModel->nummodelsurfaces; i++, psurf++)
	{
		pplane = psurf->plane;
		SSEDotProductSub(&dot, &m_vVecToEyes, &pplane->normal, &pplane->dist);
		if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) || (((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
		{
			psurf->visframe = m_iFrameCount;

			if ((psurf->flags & SURF_DRAWSKY) != 0)
				continue;

			if ((psurf->flags & SURF_DRAWTURB) != 0)
				EmitWaterPolys(psurf);
			else
				SurfaceToChain(m_pWorld->surfaces, psurf, bIsLit);
		}
	}

	//
	// Render every pass
	//
	if (!bStatic)
		RenderFirstPass();

	if (m_pCurrentEntity->curstate.rendermode == kRenderTransTexture || m_pCurrentEntity->curstate.rendermode == kRenderTransAdd || m_pCurrentEntity->curstate.rendermode == kRenderTransColor)
	{
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);

		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	if (!bStatic)
	{
		DrawDynamicLightsForEntity(m_pCurrentEntity);
		RenderFinalPasses();
		glPopMatrix();
	}

	m_pCurrentEntity->visframe = m_iFrameCount;
}

/*
====================
DrawPolyFromArray

====================
*/
void CBSPRenderer::DrawPolyFromArray(msurface_t* psurfbase, msurface_t* psurf)
{
	int surfaceIndex = psurf - psurfbase;
	brushface_t* pbrushface = m_pSurfacePointersArray[surfaceIndex];

	glDrawArrays(GL_TRIANGLES, pbrushface->start_vertex, pbrushface->num_vertexes);
}

/*
====================
SurfaceToChain

====================
*/
void CBSPRenderer::SurfaceToChain(msurface_t* psurfbase, msurface_t* s, bool dynlit)
{
	int surfaceIndex = s - psurfbase;
	brushface_t* pbrushface = m_pSurfacePointersArray[surfaceIndex];
	clientsurfdata_t* pclsurf = &m_pSurfaces[pbrushface->index];

	for (int i = 1; i < MAXLIGHTMAPS && s->styles[i] != 255 || (s->dlightframe != 0); i++)
	{

		if (GetLightStyleValue(s->styles[i]) != pclsurf->cached_light[i] || (s->dlightframe != 0))
		{
			BuildLightmap(s, surfaceIndex, m_pEngineLightmaps);

			int smax = (s->extents[0] >> 4) + 1;
			int tmax = (s->extents[1] >> 4) + 1;

			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glActiveTextureARB(GL_TEXTURE0_ARB);
			Bind2DTexture(GL_TEXTURE0_ARB, m_iEngineLightmapIndex);
			glTexSubImage2D(GL_TEXTURE_2D, 0, pclsurf->light_s, pclsurf->light_t, smax, tmax, GL_RGB, GL_UNSIGNED_BYTE, m_pBlockLights);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
			break;
		}
	}

	if (dynlit && (pclsurf->mptexture != nullptr))
	{
		s->texturechain = pclsurf->mptexture->texturechain;
		pclsurf->mptexture->texturechain = s;
	}
	else if (pclsurf->regtexture != nullptr)
	{
		s->texturechain = pclsurf->regtexture->texturechain;
		pclsurf->regtexture->texturechain = s;
	}
};

/*
====================
DrawScrollingPoly

====================
*/
void CBSPRenderer::DrawScrollingPoly(msurface_t* psurfbase, msurface_t* s)
{
	glpoly_t* p = s->polys;
	float* v = p->verts[0];

	float speed = m_pCurrentEntity->curstate.rendercolor.b;
	speed += (m_pCurrentEntity->curstate.rendercolor.g << 8);
	speed *= (gEngfuncs.GetClientTime() * 0.0625 * 0.007325);

	if (m_pCurrentEntity->curstate.rendercolor.r == 0)
		speed *= -1;

	int surfaceIndex = s - psurfbase;
	brushface_t* pbrushface = m_pSurfacePointersArray[surfaceIndex];
	brushvertex_t* pVert = &m_pBufferData[pbrushface->start_vertex];

	glBegin(GL_TRIANGLES);
	if (m_iTexPointer[0] == TC_LIGHTMAP)
	{
		for (int i = 0; i < pbrushface->num_vertexes; i++, pVert++)
		{
			glMultiTexCoord2fARB(GL_TEXTURE0_ARB, pVert->lightmaptexcoord[0], pVert->lightmaptexcoord[1]);
			glMultiTexCoord2fARB(GL_TEXTURE1_ARB, pVert->texcoord[0] + speed, pVert->texcoord[1]);
			glMultiTexCoord2fARB(GL_TEXTURE2_ARB, pVert->detailtexcoord[0] + speed, pVert->detailtexcoord[1]);
			glVertex3fv(pVert->pos);
		}
	}
	else
	{
		for (int i = 0; i < pbrushface->num_vertexes; i++, pVert++)
		{
			glMultiTexCoord2fARB(GL_TEXTURE0_ARB, pVert->texcoord[0] + speed, pVert->texcoord[1]);
			glMultiTexCoord2fARB(GL_TEXTURE1_ARB, pVert->detailtexcoord[0] + speed, pVert->detailtexcoord[1]);
			glVertex3fv(pVert->pos);
		}
	}
	glEnd();
}

/*
====================
EmitWaterPolys

====================
*/
void CBSPRenderer::EmitWaterPolys(msurface_t* fa)
{
	if (m_pCurrentEntity->curstate.skin == CONTENTS_WATER || m_pCurrentEntity->curstate.skin == CONTENTS_SLIME || m_pCurrentEntity->curstate.skin == CONTENTS_LAVA)
	{
		// only draw if it's on the top
		for (glpoly_t* bp = fa->polys; bp != nullptr; bp = bp->next)
		{
			for (int i = 0; i < bp->numverts; i++)
			{
				if (bp->verts[i][2] != (m_pCurrentEntity->curstate.maxs.z - 1))
					return;
			}
		}
	}


	SetTexEnvs(ENVSTATE_MUL);
	glActiveTextureARB(GL_TEXTURE0_ARB);
	Bind2DTexture(GL_TEXTURE0_ARB, fa->texinfo->texture->gl_texturenum);

	float fltime = gEngfuncs.GetClientTime();
	for (glpoly_t* p = fa->polys; p != nullptr; p = p->next)
	{
		glBegin(GL_POLYGON);
		for (int i = 0; i < p->numverts; i++)
		{
			float os = p->verts[i][3];
			float ot = p->verts[i][4];

			float s = os + turbsin[(int)((ot * 0.125 + fltime) * 40) & 255];
			float t = ot + turbsin[(int)((os * 0.125 + fltime) * 40) & 255];
			float ssin = turbsin[(int)((os * 0.125 + (fltime * 3.2)) * 40) & 255];
			float tsin = turbsin[(int)((ot * 0.125 + (fltime * 3.2)) * 40) & 255];
			float height = (ssin - tsin) * m_pCurrentEntity->curstate.scale;

			glMultiTexCoord2fARB(GL_TEXTURE0_ARB, s * (1.0 / 64), t * (1.0 / 64));
			glVertex3f(p->verts[i][0], p->verts[i][1], p->verts[i][2] + height);
		}
		glEnd();
	}

	if (m_pCvarWireFrame->value >= 1)
	{
		SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glLineWidth(1);

		if (m_pCvarWireFrame->value >= 2)
			glDisable(GL_DEPTH_TEST);

		if (gHUD.m_pFogSettings.active)
			glDisable(GL_FOG);

		if (m_pCurrentEntity->index == 0)
			glColor4f(1.0, 0.0, 0.0, 1.0);
		else
			glColor4f(1.0, 0.0, 1.0, 1.0);

		for (glpoly_t* p = fa->polys; p != nullptr; p = p->next)
		{
			glBegin(GL_POLYGON);
			for (int i = 0; i < p->numverts; i++)
			{
				float height = (sin(p->verts[i][3] * 0.125 + (gEngfuncs.GetClientTime() * 5)) * 10 - sin(p->verts[i][4] * 0.125 + (gEngfuncs.GetClientTime() * 5)) * 15) * m_pCurrentEntity->curstate.scale;
				glVertex3f(p->verts[i][0], p->verts[i][1], p->verts[i][2] + height);
			}
			glEnd();
		}

		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		if (m_pCvarWireFrame->value >= 2)
			glEnable(GL_DEPTH_TEST);

		if (gHUD.m_pFogSettings.active)
			glEnable(GL_FOG);
	}
}

/*
====================
MarkLights

====================
*/
void CBSPRenderer::MarkLights(cl_dlight_t* pLight, int iBit, mnode_t* node)
{
	if (node->contents < 0)
		return;

	mplane_t* splitplane = node->plane;
	float dist /*= DotProduct (pLight->origin, splitplane->normal) - splitplane->dist*/;
	SSEDotProductSub(&dist, &pLight->origin, &splitplane->normal, &splitplane->dist);

	if (dist > pLight->radius)
	{
		MarkLights(pLight, iBit, node->children[0]);
		return;
	}
	if (dist < -pLight->radius)
	{
		MarkLights(pLight, iBit, node->children[1]);
		return;
	}

	msurface_t* surf = m_pWorld->surfaces + node->firstsurface;
	for (int i = 0; i < node->numsurfaces; i++, surf++)
	{
		if (surf->dlightframe != m_iFrameCount)
		{
			surf->dlightframe = m_iFrameCount;
			surf->dlightbits = 0;
		}
		surf->dlightbits |= iBit;
	}

	MarkLights(pLight, iBit, node->children[0]);
	MarkLights(pLight, iBit, node->children[1]);
}

/*
====================
PushDynLights

====================
*/
void CBSPRenderer::PushDynLights()
{
	if (m_bShaderSupport && m_pCvarWorldShaders->value >= 1)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	cl_dlight_t* dl = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die <= gEngfuncs.GetClientTime() || (dl->radius == 0.0f))
			continue;

		MarkLights(dl, 1 << i, m_pWorld->nodes);
	}
}

/*
====================
AnimateLight

====================
*/
void CBSPRenderer::AnimateLight()
{
	int i, k;

	i = (int)(gEngfuncs.GetClientTime() * 10);
	for (auto& lightStyle : m_vectorLightStyles)
	{
		const std::string& strStyle = std::get<0>(lightStyle);
		int& lightValue = std::get<1>(lightStyle);

		if (strStyle.empty())
		{
			lightValue = 256; // Default
		}
		else
		{
			k = i % strStyle.length();
			k = strStyle[k] - 'a';
			k = k * 22;

			lightValue = k;
		}
	}
}


/*
====================
AddDynamicLights

====================
*/
void CBSPRenderer::AddDynamicLights(msurface_t* surf)
{
	Vector impact, local;

	int smax = (surf->extents[0] >> 4) + 1;
	int tmax = (surf->extents[1] >> 4) + 1;
	mtexinfo_t* tex = surf->texinfo;

	cl_dlight_t* dl = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if ((surf->dlightbits & (1 << i)) == 0)
			continue;

		Vector origin = dl->origin;
		if (IsEntityMoved(m_pCurrentEntity) != 0)
		{
			origin = origin - m_pCurrentEntity->origin;
			if ((m_pCurrentEntity->angles[0] != 0.0f) || (m_pCurrentEntity->angles[1] != 0.0f) || (m_pCurrentEntity->angles[2] != 0.0f))
			{
				Vector forward, right, up, temp;
				AngleVectors(m_pCurrentEntity->angles, forward, right, up);

				temp = origin;
				DotProductSSE(&origin[0], temp, forward);
				DotProductSSE(&origin[1], temp, right);
				DotProductSSE(&origin[2], temp, up);
				origin[1] = -origin[1];
			}
		}

		float dist;
		SSEDotProductSub(&dist, &origin, &surf->plane->normal, &surf->plane->dist);
		float rad = dl->radius - fabs(dist);

		for (int j = 0; j < 3; j++)
			impact[j] = origin[j] - surf->plane->normal[j] * dist;

		local[0] = DotProduct(impact, tex->vecs[0]) + tex->vecs[0][3] - surf->texturemins[0];
		local[1] = DotProduct(impact, tex->vecs[1]) + tex->vecs[1][3] - surf->texturemins[1];

		int fsacc;
		int ftacc = 0;
		color24* bl = m_pBlockLights;

		for (int t = 0; t < tmax; t++, ftacc += 16)
		{
			int td = local[1] - ftacc;

			if (td < 0)
				td = -td;

			fsacc = 0;
			for (int s = 0; s < smax; s++, fsacc += 16, bl++)
			{
				int sd = local[0] - fsacc;

				if (sd < 0)
					sd = -sd;

				if (sd > td)
					dist = sd + (td >> 1);
				else
					dist = td + (sd >> 1);

				if (dist < rad)
				{
					int iR = bl->r + (rad - dist) * dl->color[0];
					int iG = bl->g + (rad - dist) * dl->color[1];
					int iB = bl->b + (rad - dist) * dl->color[2];
					ClampColor(iR, iG, iB, bl);
				}
			}
		}
	}
}


/*
====================
BuildLightmap

====================
*/
void CBSPRenderer::BuildLightmap(msurface_t* surf, int surfindex, color24* out)
{
	color24* bl = m_pBlockLights;
	color24* lightmap = surf->samples;

	int smax = (surf->extents[0] >> 4) + 1;
	int tmax = (surf->extents[1] >> 4) + 1;
	int size = smax * tmax;

	if ((lightmap == nullptr) || size > BLOCKLIGHTS_SIZE)
		return;

	for (int i = 0; i < size; i++)
	{
		m_pBlockLights[i].r = lightmap[i].r;
		m_pBlockLights[i].g = lightmap[i].g;
		m_pBlockLights[i].b = lightmap[i].b;
	}

	for (int maps = 1; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++)
	{
		lightmap += size; // skip to next lightmap
		m_pSurfaces[surfindex].cached_light[maps] = GetLightStyleValue(surf->styles[maps]);
		if (m_pSurfaces[surfindex].cached_light[maps] != 0)
		{
			float scale = (float)GetLightStyleValue(surf->styles[maps]) / 255;
			for (int i = 0; i < size; i++)
			{
				int iR = (int)m_pBlockLights[i].r + (int)lightmap[i].r * scale;
				int iG = (int)m_pBlockLights[i].g + (int)lightmap[i].g * scale;
				int iB = (int)m_pBlockLights[i].b + (int)lightmap[i].b * scale;
				ClampColor(iR, iG, iB, &m_pBlockLights[i]);
			}
		}
	}

	if (surf->dlightframe == m_iFrameCount && (surf->dlightbits != 0))
		AddDynamicLights(surf);
	else if ((surf->dlightframe != 0) && surf->dlightframe != m_iFrameCount)
		surf->dlightframe = 0;

	for (int i = 0; i < size; i++)
	{
		// Darken pixels with low values, helps make maps darker
		float flIntensity = (m_pBlockLights[i].r + m_pBlockLights[i].g + m_pBlockLights[i].b) / 3;
		flIntensity = flIntensity / 50;

		if (flIntensity > 1)
			flIntensity = 1;

		m_pBlockLights[i].r = m_pBlockLights[i].r * flIntensity;
		m_pBlockLights[i].g = m_pBlockLights[i].g * flIntensity;
		m_pBlockLights[i].b = m_pBlockLights[i].b * flIntensity;
	}

	int column = surf->lightmaptexturenum % LIGHTMAP_NUMROWS;
	int row = (surf->lightmaptexturenum / LIGHTMAP_NUMROWS) % LIGHTMAP_NUMCOLUMNS;

	m_pSurfaces[surfindex].light_s = surf->light_s + BLOCK_WIDTH * column;
	m_pSurfaces[surfindex].light_t = surf->light_t + BLOCK_HEIGHT * row;

	for (int i = 0; i < tmax; i++)
	{
		color24* dest = out + BLOCK_WIDTH * BLOCK_HEIGHT * LIGHTMAP_NUMCOLUMNS * row + BLOCK_WIDTH * column;
		dest += (((BLOCK_WIDTH * LIGHTMAP_NUMCOLUMNS * surf->light_t) + surf->light_s) + (BLOCK_WIDTH * LIGHTMAP_NUMCOLUMNS * i));

		for (int j = 0; j < smax; j++)
		{
			dest[j].r = bl->r;
			dest[j].g = bl->g;
			dest[j].b = bl->b;
			bl++;
		}
	}
};

/*
====================
UploadLightmaps

====================
*/
void CBSPRenderer::UploadLightmaps()
{
	ClearLightStyleValues();
	memset(m_pEngineLightmaps, 0, sizeof(m_pEngineLightmaps));
	memset(m_pDetailLightmaps, 0, sizeof(m_pDetailLightmaps));
	m_iNumLightmaps = NULL;

	//
	// Allocate all surface infos
	//
	m_pSurfaces = new clientsurfdata_t[(m_pWorld->numsurfaces + m_iNumDetailSurfaces)];
	memset(m_pSurfaces, NULL, sizeof(clientsurfdata_t) * (m_pWorld->numsurfaces + m_iNumDetailSurfaces));
	m_iNumSurfaces = m_pWorld->numsurfaces + m_iNumDetailSurfaces;

	if (m_pWorld->lightdata != nullptr)
	{
		//
		// Convert and merge lightmaps into one
		//
		for (int i = 0; i < m_pWorld->numsurfaces; i++)
		{
			msurface_t* pSurf = &m_pWorld->surfaces[i];

			if ((pSurf->flags & (SURF_DRAWSKY | SURF_DRAWTURB)) != 0)
				continue;

			BuildLightmap(pSurf, i, m_pEngineLightmaps);

			if (pSurf->lightmaptexturenum > m_iNumLightmaps)
				m_iNumLightmaps = pSurf->lightmaptexturenum;
		}
	}
	else
	{
		//
		// Count lightmaps anyway
		//
		for (int i = 0; i < m_pWorld->numsurfaces; i++)
		{
			msurface_t* pSurf = &m_pWorld->surfaces[i];

			if ((pSurf->flags & (SURF_DRAWSKY | SURF_DRAWTURB)) != 0)
				continue;

			if (pSurf->lightmaptexturenum > m_iNumLightmaps)
				m_iNumLightmaps = pSurf->lightmaptexturenum;
		}

		//
		// Fill with half-bright
		//
		memset(m_pEngineLightmaps, 128, sizeof(m_pEngineLightmaps));
	}

	//
	// Upload the large texture
	//
	glBindTexture(GL_TEXTURE_2D, m_iEngineLightmapIndex);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, 3, LIGHTMAP_RESOLUTION, LIGHTMAP_RESOLUTION, 0, GL_RGB, GL_UNSIGNED_BYTE, m_pEngineLightmaps);

	if (m_iNumDetailSurfaces == 0)
		return;

	//
	// Load lightmaps of detail surfaces
	//
	int iSurfaceIndex = m_pWorld->numsurfaces;
	for (int i = 0; i < m_iNumDetailObjects; i++)
	{
		msurface_t* psurf = m_pDetailObjectSurfaces + m_pDetailObjects[i].firstsurface;
		for (int j = 0; j < m_pDetailObjects[i].numsurfaces; j++, psurf++)
		{
			// Upload it
			BuildLightmap(psurf, iSurfaceIndex, m_pDetailLightmaps);

			// Append
			iSurfaceIndex++;
		}
	}

	//
	// Upload the large texture
	//
	glBindTexture(GL_TEXTURE_2D, m_iDetailLightmapIndex);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, 3, LIGHTMAP_RESOLUTION, LIGHTMAP_RESOLUTION, 0, GL_RGB, GL_UNSIGNED_BYTE, m_pDetailLightmaps);
}

/*
====================
Bind2DTexture

====================
*/
void CBSPRenderer::Bind2DTexture(GLenum texture, GLuint id)
{
	int idx = texture - GL_TEXTURE0_ARB;
	if (m_uiCurrentBinds[idx] != id)
	{
		glActiveTextureARB(texture);
		glBindTexture(GL_TEXTURE_2D, id);

		m_uiCurrentBinds[idx] = id;
	}
}

/*
====================
SetTexEnv_Internal

====================
*/
void CBSPRenderer::SetTexEnv_Internal(int env)
{
	switch (env)
	{
	case ENVSTATE_OFF:
		glDisable(GL_TEXTURE_2D);
		break;

	case ENVSTATE_REPLACE:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
		break;

	case ENVSTATE_MUL_CONST:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_MODULATE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_CONSTANT_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		break;

	case ENVSTATE_MUL_PREV_CONST:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_MODULATE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_PREVIOUS_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_PRIMARY_COLOR_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		break;

	case ENVSTATE_MUL:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		break;

	case ENVSTATE_MUL_X2:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_MODULATE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_PREVIOUS_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 2);
		break;

	case ENVSTATE_ADD:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_ADD);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_PREVIOUS_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		break;

	case ENVSTATE_DOT:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_DOT3_RGBA_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_PREVIOUS_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		break;

	case ENVSTATE_DOT_CONST:
		glEnable(GL_TEXTURE_2D);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_DOT3_RGBA_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_CONSTANT_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);
		break;

	case ENVSTATE_PREVCOLOR_CURALPHA:
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_REPLACE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, GL_PREVIOUS_ARB);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 1);

		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA_ARB, GL_REPLACE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA_ARB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA_ARB, GL_SRC_ALPHA);
		glTexEnvi(GL_TEXTURE_ENV, GL_ALPHA_SCALE, 1);
		break;
	}
}
/*
====================
SetTexEnvs

====================
*/
void CBSPRenderer::SetTexEnvs(int env0, int env1, int env2, int env3)
{
	if (m_iEnvStates[0] != env0)
	{
		glActiveTextureARB(GL_TEXTURE0_ARB);
		SetTexEnv_Internal(env0);
		m_iEnvStates[0] = env0;
	}
	if (m_iEnvStates[1] != env1)
	{
		glActiveTextureARB(GL_TEXTURE1_ARB);
		SetTexEnv_Internal(env1);
		m_iEnvStates[1] = env1;
	}
	if (m_iEnvStates[2] != env2)
	{
		glActiveTextureARB(GL_TEXTURE2_ARB);
		SetTexEnv_Internal(env2);
		m_iEnvStates[2] = env2;
	}
	if (m_iEnvStates[3] != env3)
	{
		glActiveTextureARB(GL_TEXTURE3_ARB);
		SetTexEnv_Internal(env3);
		m_iEnvStates[3] = env3;
	}
};

/*
====================
TextureAnimation

====================
*/
texture_t* CBSPRenderer::TextureAnimation(texture_t* base, int frame)
{
	int reletive;
	int count;

	if (frame != 0)
	{
		if (base->alternate_anims != nullptr)
			base = base->alternate_anims;
	}

	if ((base->name[0] != '+') || (base->anim_total == 0))
		return base;

	reletive = (int)(gEngfuncs.GetClientTime() * 20) % base->anim_total;

	count = 0;
	while (base->anim_min > reletive || base->anim_max <= reletive)
	{
		base = base->anim_next;
		if (base == nullptr)
			gEngfuncs.Con_Printf("TextureAnimation: broken cycle");
		if (++count > 100)
			gEngfuncs.Con_Printf("TextureAnimation: infinite cycle");
	}

	return base;
}

/*
====================
LoadDetailTexture

====================
*/
cl_texture_t* CBSPRenderer::LoadDetailTexture(const std::string& texname)
{
	cl_texture_t* pTexture = gTextureLoader.LoadTexture("gfx/textures/details/" + texname + ".dds");

	if (pTexture == nullptr)
		return nullptr;

	return pTexture;
};

/*
====================
ParseDetailTextureFile

====================
*/
void CBSPRenderer::ParseDetailTextureFile()
{
	std::string levelName = gEngfuncs.pfnGetLevelName();
	if (levelName.empty())
		return;

	// Remove ".bsp" extension and append "_detail.txt"
	levelName.erase(levelName.length() - 4);
	levelName += ("_detail.txt");

	FranUtils::FileSystem::ComplexStringMap parsedData;
	bool result = FranUtils::FileSystem::ParseSpacedFile(levelName, parsedData);
	
	if (!result)
	{
		gEngfuncs.Con_Printf("BSP Renderer: Failed to load detail texture file for %s\n", levelName.c_str());
		return;
	}

	int iter = 0;
	for (const auto& entry : parsedData)
	{
		//if (m_iNumDetailTextures >= MAX_DETAIL_TEXTURES)
		//{
		//	gEngfuncs.Con_Printf("BSP Renderer: Too many entries in detail texture file %s\n", levelName.c_str());
		//	break;
		//}

		const std::string& texture = entry.first;
		const auto& values = entry.second;

		if (values.size() < 3)
		{
			gEngfuncs.Con_Printf("BSP Renderer: Error in detail texture file %s: not enough values for texture %s\n",
				levelName.c_str(), texture.c_str());
			continue;
		}

		std::string detailTexture = values[0];
		float xscale = std::stof(values[1]) / 2;
		float yscale = std::stof(values[2]) / 2;

		if (texture.length() > 32 || detailTexture.length() > 32)
		{
			gEngfuncs.Con_Printf("BSP Renderer: Error in detail texture file %s: token too large\n", levelName.c_str());
			gEngfuncs.Con_Printf("(entry %d: %s - %s)\n", iter, texture.c_str(), detailTexture.c_str());
			continue;
		}

		cl_texture_t* pTexture = LoadDetailTexture(detailTexture);
		if (!pTexture)
			continue;

		m_vectorDetailTextures.push_back(DetailTexture(FranUtils::StringUtils::LowerCase(texture), detailTexture, pTexture->iIndex, xscale, yscale));
		iter++;
	}
}


/*
====================
LoadDetailTextures

====================
*/
void CBSPRenderer::LoadDetailTextures()
{
	ParseDetailTextureFile();

	for (int i = 0; i < m_iNumTextures; ++i)
	{
		if (m_pNormalTextureList[i].name[0] == 0)
			continue;

		std::string texName = FranUtils::StringUtils::LowerCase(m_pNormalTextureList[i].name);

		auto it = std::find_if(m_vectorDetailTextures.begin(), m_vectorDetailTextures.end(),
			[&texName](const DetailTexture& detailTex)
			{
				return detailTex.texname == texName;
			});


		if (it != m_vectorDetailTextures.end())
		{
			int j = std::distance(m_vectorDetailTextures.begin(), it);
			m_pNormalTextureList[i].offsets[2] = j;
			m_pNormalTextureList[i].offsets[3] = it->texindex;
		}
	}
}

/*
====================
FindIntersectionPoint

====================
*/
Vector CBSPRenderer::FindIntersectionPoint(const Vector& p1, const Vector& p2, const Vector& normal, const Vector& planepoint, float epsilon)
{
	Vector dir = p2 - p1;
	float denom = DotProduct(dir, normal);

	// Almost parallel
	if (fabs(denom) < epsilon)
		return Vector(FLT_MAX, FLT_MAX, FLT_MAX);

	float t = DotProduct(planepoint - p1, normal) / denom;

	if (t < -epsilon || t > 1 + epsilon)
		return Vector(FLT_MAX, FLT_MAX, FLT_MAX);

	return p1 + dir * t;
};

/*
====================
RemoveDuplicateVertices

====================
*/
void CBSPRenderer::RemoveDuplicateVertices(std::vector<Vector>& vecOut, float epsilon)
{
	std::vector<Vector> cleaned;
	cleaned.reserve(vecOut.size());

	for (size_t i = 0; i < vecOut.size(); i++)
	{
		bool dup = false;
		for (size_t j = 0; j < cleaned.size(); j++)
		{
			if ((cleaned[j] - vecOut[i]).Length() <= epsilon)
			{
				dup = true;
				break;
			}
		}
		if (!dup)
			cleaned.push_back(vecOut[i]);
	}

	if (cleaned.size() >= 3)
		vecOut = std::move(cleaned);
}

/*
====================
EnsureCounterClockwise

====================
*/
void CBSPRenderer::EnsureCounterClockwise(std::vector<Vector>& vecOut, const Vector& normal)
{
	if (vecOut.size() < 3)
		return; // Not a polygon wtf

	Vector n(0, 0, 0);

	for (size_t i = 0; i < vecOut.size(); i++)
	{
		const Vector& v0 = vecOut[i];
		const Vector& v1 = vecOut[(i + 1) % vecOut.size()];

		n.x += (v0.y - v1.y) * (v0.z + v1.z);
		n.y += (v0.z - v1.z) * (v0.x + v1.x);
		n.z += (v0.x - v1.x) * (v0.y + v1.y);
	}

	if (DotProduct(n, normal) < 0)
		std::reverse(vecOut.begin(), vecOut.end());
}


static void SetOutVectorIndex(const Vector& vector, size_t index, std::vector<Vector>& vecOut)
{
	if (vecOut.size() <= index)
		vecOut.resize(index + 1);
	vecOut[index] = vector;
}

/*
====================
ClipPolygonByPlane
====================
*/
int CBSPRenderer::ClipPolygonByPlane(const std::vector<Vector>& vecIn, Vector normal, Vector planepoint, std::vector<Vector>& vecOut)
{
	vecOut.clear(); // Reset output polygon

	if (vecIn.size() < 3)
		return 0; // Not a valid polygon

	std::vector<Vector> clippedPolygon;
	size_t numPoints = vecIn.size();

	// Each clip plane can add at most one extra vertex to a convex polygon
	clippedPolygon.reserve(numPoints + 2);

	for (size_t i = 0; i < numPoints; i++)
	{
		size_t next = (i + 1) % numPoints; // Wrap around to the first vertex

		float d1 = DotProduct(vecIn[i] - planepoint, normal);
		float d2 = DotProduct(vecIn[next] - planepoint, normal);

		bool inside1 = d1 >= 0;
		bool inside2 = d2 >= 0;

		if (inside1)
			clippedPolygon.push_back(vecIn[i]); // Keep current vertex if it's inside

		if (inside1 != inside2) // Edge crosses the plane
		{
			Vector intersection = FindIntersectionPoint(vecIn[i], vecIn[next], normal, planepoint);
			if (intersection.x != FLT_MAX)
				clippedPolygon.push_back(intersection);
		}
	}

	if (clippedPolygon.size() < 3)
		return 0; // Clipping resulted in an invalid polygon

	// Clean up the polygon
	RemoveDuplicateVertices(clippedPolygon);

	vecOut = std::move(clippedPolygon);
	return vecOut.size();
}

/*
====================
GetUpRight

====================
*/
void CBSPRenderer::GetUpRight(Vector forward, Vector& up, Vector& right)
{
	up = Vector();

	if ((forward.x != 0.0f) || (forward.y != 0.0f))
		up.z = 1;
	else
		up.x = 1;

	right = CrossProduct(forward, up);
	VectorNormalizeFast(right);

	up = CrossProduct(forward, right);
	VectorNormalizeFast(up);
};

/*
====================
LoadDecalTexture

====================
*/
cl_texture_t* CBSPRenderer::LoadDecalTexture(const std::string& texname)
{
	cl_texture_t* pTexture = gTextureLoader.LoadTexture("gfx/textures/decals/" + texname + ".dds");

	if (pTexture == nullptr)
	{
		gEngfuncs.Con_Printf("BSP Renderer: Missing decal texture %s!\n", std::string("gfx/textures/decals/" + texname + ".dds").c_str());
		return nullptr;
	}

	// ALWAYS Bind
	glBindTexture(GL_TEXTURE_2D, pTexture->iIndex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	return pTexture;
};

/*
====================
LoadDecals

====================
*/
void CBSPRenderer::LoadDecals()
{
	std::ifstream decalInfoFile;
	bool result = FranUtils::FileSystem::OpenInputFile("gfx/textures/decals/decalinfo.txt", decalInfoFile);

	if (!result)
	{
		gEngfuncs.Con_Printf("BSP Renderer: Failed to load decal info file!\n");
		return;
	}

	// Structure is like so:
	// groupname
	// {
	// decaltexname xsize ysize
	// decaltexname xsize ysize
	// ...
	// }
	// groupname
	// {
	// decaltexname xsize ysize
	// ...
	// }

	std::string line;
	std::string groupName;
	while (std::getline(decalInfoFile, line))
	{
		if (line.empty())
			continue;

		if (line[0] == '{')
		{
			if (groupName.empty())
			{
				gEngfuncs.Con_Printf("BSP Renderer: Warning while parsing decal info: group name is empty!\n");
				continue;
			}

			while (std::getline(decalInfoFile, line))
			{
				if (line.empty())
					continue;

				if (line[0] == '}')
					break;

				std::vector<std::string> tokens = FranUtils::StringUtils::SplitWords(line);
				if (tokens.size() < 3)
				{
					gEngfuncs.Con_Printf("BSP Renderer: Error in decal info file: not enough values for decal texture!\n");
					continue;
				}

				std::string texName = FranUtils::StringUtils::LowerCase(tokens[0]);
				int xsize = std::stoi(tokens[1]) / 2;
				int ysize = std::stoi(tokens[2]) / 2;

				cl_texture_t* pTexture = LoadDecalTexture(texName);
				if (!pTexture)
					continue;

				m_mapDecalTexGroups[groupName][texName] = DecalTexture(texName, pTexture->iIndex, xsize, ysize, groupName);
			}
		}
		else
		{
			groupName = FranUtils::StringUtils::LowerCase(line);
		}
	}

};

/*
====================
AllocDecal

====================
*/
size_t CBSPRenderer::AllocDecal()
{
	m_vectorDecals.push_back(CustomDecal());

	// TODO: Should we make an adjustable max number
	// of decals so we don't run out of memory?
	//
	// If we're gonna recycle decals, for example, we should clear the polys
	// 
	//	auto& ret = m_vectorDecals.back();
	//  if (ret.polys.size() != 0)
	//  {
	//	  ret.polys.clear();
	//  }

	return m_vectorDecals.size() - 1;
}

/*
====================
AllocStaticDecal

====================
*/
size_t CBSPRenderer::AllocStaticDecal()
{
	m_vectorStaticDecals.push_back(CustomDecal());
	return m_vectorStaticDecals.size() - 1;
}

/*
====================
FindGroupByDecalName

====================
*/
std::string CBSPRenderer::FindGroupByDecalName(const std::string& name)
{
	for (auto& group : m_mapDecalTexGroups)
	{
		for(auto& decal : group.second)
		{
			if (decal.second.name == name)
				return decal.second.group; // or group.first
		}
	}

	// We couldn'T find an exact match, so we'll try to find a group that contains the name
	for (auto& group : m_mapDecalTexGroups)
	{
		for (auto& decal : group.second)
		{
			if (FranUtils::StringUtils::HasSubstring(decal.second.name, name))
				return decal.second.group; // or group.first
		}
	}

	return "";
}

/*
====================
GetRandomDecalFromGroup

====================
*/
std::string CBSPRenderer::GetRandomDecalFromGroup(const std::string& group)
{
	const auto& groupRef = m_mapDecalTexGroups[group];

	if (groupRef.size() == 0)
		return "";

	if (groupRef.size() == 1)
		return groupRef.begin()->second.name;

	auto randm = gEngfuncs.pfnRandomLong(0, groupRef.size() - 1);

	for (const auto& item : groupRef)
	{
		if (randm == 0)
			return item.second.name;
		randm--;
	}

	return "";
}

/*
====================
CullDecalBBox

====================
*/
bool CBSPRenderer::CullDecalBBox(Vector mins, Vector maxs)
{
	if (mins[0] > m_vDecalMaxs[0])
		return true;

	if (mins[1] > m_vDecalMaxs[1])
		return true;

	if (mins[2] > m_vDecalMaxs[2])
		return true;

	if (maxs[0] < m_vDecalMins[0])
		return true;

	if (maxs[1] < m_vDecalMins[1])
		return true;

	if (maxs[2] < m_vDecalMins[2])
		return true;

	return false;
}

/*
====================
CreateDecal

====================
*/
void CBSPRenderer::CreateDecal(Vector endpos, Vector pnormal, const std::string& name, bool persistent)
{
	Vector mins, maxs;
	Vector decalpos, decalnormal;

	m_pWorld = IEngineStudio.GetModelByIndex(1);
	if (m_pWorld == nullptr)
	{
		m_vectorMsgCache.push_back(DecalMessage(name, endpos, pnormal, false));

		return;
	}

	std::string decalTexGroup = name;
	std::string decalTexName = gBSPRenderer.GetRandomDecalFromGroup(name);

	if (decalTexName.empty())
	{
		decalTexGroup = gBSPRenderer.FindGroupByDecalName(name);

		if (decalTexGroup.empty())
			return;

		decalTexName = gBSPRenderer.GetRandomDecalFromGroup(name);

		if (decalTexName.empty())
			return;
	}

	DecalTexture& decalTex = m_mapDecalTexGroups[decalTexGroup][decalTexName];

	int xsize = decalTex.xsize;
	int ysize = decalTex.ysize;

	float radius = (xsize > ysize) ? xsize : ysize;

	m_vDecalMins[0] = endpos[0] - radius;
	m_vDecalMins[1] = endpos[1] - radius;
	m_vDecalMins[2] = endpos[2] - radius;
	m_vDecalMaxs[0] = endpos[0] + radius;
	m_vDecalMaxs[1] = endpos[1] + radius;
	m_vDecalMaxs[2] = endpos[2] + radius;

	// Use an index rather than a raw pointer so that push_back inside AllocDecal
	// cannot invalidate the pointer via a vector reallocation.
	size_t newDecalIndex = SIZE_MAX;
	bool isStatic = persistent;

	if (persistent)
	{
		newDecalIndex = AllocStaticDecal();
		if (newDecalIndex == SIZE_MAX || newDecalIndex >= m_vectorStaticDecals.size())
			return;
	}
	else
	{
		// TODO: Add CVAR to disable removing overlapping decals

		for (size_t di = 0; di < m_vectorDecals.size(); di++)
		{
			auto& decal = m_vectorDecals[di];

			if (decal.textureBinding.decalGroup != decalTex.group)
				continue;

			DecalTexture& tempDecalTex = m_mapDecalTexGroups[decal.textureBinding.decalGroup][decal.textureBinding.decalGroupMember];
			xsize = tempDecalTex.xsize;
			ysize = tempDecalTex.ysize;
			radius = (xsize > ysize) ? xsize : ysize;

			mins[0] = decal.position[0] - radius;
			mins[1] = decal.position[1] - radius;
			mins[2] = decal.position[2] - radius;
			maxs[0] = decal.position[0] + radius;
			maxs[1] = decal.position[1] + radius;
			maxs[2] = decal.position[2] + radius;

			if (!CullDecalBBox(mins, maxs))
			{
				decal = CustomDecal(); // recycle this slot
				newDecalIndex = di;
				break;
			}
		}

		if (newDecalIndex == SIZE_MAX)
		{
			// AllocDecal may push_back and reallocate -- safe because we hold an index, not a pointer
			newDecalIndex = AllocDecal();
			if (newDecalIndex == SIZE_MAX || newDecalIndex >= m_vectorDecals.size())
				return;
		}
	}

	// Resolve index to pointer only after all allocations are done.
	CustomDecal* newDecal = isStatic ? &m_vectorStaticDecals[newDecalIndex]
									 : &m_vectorDecals[newDecalIndex];

	newDecal->textureBinding = decalTex;
	newDecal->position = endpos;
	newDecal->normal = pnormal;

	RecursiveCreateDecal(m_pWorld->nodes, decalTex, newDecal, endpos, pnormal);

	for (int i = 1; i < MAXRENDERENTS; i++)
	{
		cl_entity_t* pEntity = gEngfuncs.GetEntityByIndex(i);

		if (pEntity == nullptr)
			break;

		if (pEntity->model == nullptr)
			continue;

		if (pEntity->model->type != mod_brush)
			continue;

		if (pEntity->curstate.solid == SOLID_NOT)
			continue;

		if ((pEntity->angles[0] != 0.0f) || (pEntity->angles[1] != 0.0f) || (pEntity->angles[2] != 0.0f))
		{
			mins[0] = pEntity->origin[0] - pEntity->model->radius;
			mins[1] = pEntity->origin[1] - pEntity->model->radius;
			mins[2] = pEntity->origin[2] - pEntity->model->radius;
			maxs[0] = pEntity->origin[0] + pEntity->model->radius;
			maxs[1] = pEntity->origin[1] + pEntity->model->radius;
			maxs[2] = pEntity->origin[2] + pEntity->model->radius;
		}
		else
		{
			mins = pEntity->origin + pEntity->model->mins;
			maxs = pEntity->origin + pEntity->model->maxs;
		}

		if (CullDecalBBox(mins, maxs))
			continue;

		if ((pEntity->origin[0] != 0.0f) || (pEntity->origin[1] != 0.0f) || (pEntity->origin[2] != 0.0f))
		{
			decalpos = endpos - pEntity->origin;
			if ((pEntity->angles[0] != 0.0f) || (pEntity->angles[1] != 0.0f) || (pEntity->angles[2] != 0.0f))
			{
				Vector temp, forward, right, up;
				AngleVectors(pEntity->angles, forward, right, up);

				temp = decalpos;
				decalpos[0] = DotProduct(temp, forward);
				decalpos[1] = -DotProduct(temp, right);
				decalpos[2] = DotProduct(temp, up);

				temp = pnormal;
				decalnormal[0] = DotProduct(temp, forward);
				decalnormal[1] = -DotProduct(temp, right);
				decalnormal[2] = DotProduct(temp, up);
			}
			else
			{
				decalpos = endpos - pEntity->origin;
				decalnormal = pnormal;
			}
		}
		else
		{
			decalnormal = pnormal;
			decalpos = endpos;
		}

		msurface_t* surf = &m_pWorld->surfaces[pEntity->model->firstmodelsurface];
		for (int k = 0; k < pEntity->model->nummodelsurfaces; k++, surf++)
		{
			float dot;
			mplane_t* pplane = surf->plane;
			SSEDotProductSub(&dot, &decalpos, &pplane->normal, &pplane->dist);

			if (dot < 0)
				dot *= -1;

			if (dot < radius)
			{
				Vector normal = pplane->normal;

				if ((surf->flags & SURF_PLANEBACK) != 0)
					VectorInverse(normal);

				if (DotProduct(normal, decalnormal) < 0.01)
					continue;

				DecalSurface(surf, decalTex, pEntity, newDecal, decalpos, decalnormal);
			}
		}
	}
}

/*
====================
RecursiveCreateDecal

====================
*/
void CBSPRenderer::RecursiveCreateDecal(mnode_t* node, DecalTexture& texture, CustomDecal* pDecal, Vector endpos, Vector pnormal)
{
	if (node->contents == CONTENTS_SOLID)
		return; // solid

	if (node->contents < 0)
		return;

	if (CullDecalBBox(node->minmaxs, (node->minmaxs + 3)))
		return;

	int xsize = texture.xsize;
	int ysize = texture.ysize;

	float radius = (xsize > ysize) ? xsize : ysize;

	int side;
	float dot;
	mplane_t* plane = node->plane;

	switch (plane->type)
	{
	case PLANE_X:
		dot = endpos[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = endpos[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = endpos[2] - plane->dist;
		break;
	default:
		SSEDotProductSub(&dot, &endpos, &plane->normal, &plane->dist);
		break;
	}

	if (dot >= 0)
		side = 0;
	else
		side = 1;

	// recurse down the children, front side first
	RecursiveCreateDecal(node->children[side], texture, pDecal, endpos, pnormal);

	// draw stuff
	int c = node->numsurfaces;
	if (c != 0)
	{
		msurface_t* surf = m_pWorld->surfaces + node->firstsurface;

		if (dot < 0 - BACKFACE_EPSILON)
			side = SURF_PLANEBACK;
		else if (dot > BACKFACE_EPSILON)
			side = 0;

		for (; c != 0; c--, surf++)
		{
			float dot;
			mplane_t* pplane = surf->plane;
			SSEDotProductSub(&dot, &endpos, &pplane->normal, &pplane->dist);

			if (dot < 0)
				dot *= -1;

			if (dot < radius)
			{
				Vector normal = pplane->normal;

				if ((surf->flags & SURF_PLANEBACK) != 0)
					VectorInverse(normal);

				if (DotProduct(normal, pnormal) < 0.01)
					continue;

				DecalSurface(surf, texture, nullptr, pDecal, endpos, pnormal);
			}
		}
	}

	RecursiveCreateDecal(node->children[side == 0], texture, pDecal, endpos, pnormal);
}

/*
====================
DecalSurface

====================
*/
void CBSPRenderer::DecalSurface(msurface_t* surf, DecalTexture& texture, cl_entity_t* pEntity, CustomDecal* pDecal, Vector endpos, Vector pnormal)
{
	Vector norm;
	Vector right, up;

	std::vector<Vector> dverts1;
	std::vector<Vector> dverts2;

	if ((pEntity != nullptr) && surf->texinfo->texture->name[0] == '{' && pEntity->curstate.rendermode == kRenderTransAlpha)
		return;

	if ((FranUtils::StringUtils::HasInsensitiveSubstring(surf->texinfo->texture->name, "scroll")) && pEntity->curstate.eflags == EFLAG_CONVEYOR)
		return;

	if (((surf->flags & SURF_DRAWTURB) != 0) || ((surf->flags & SURF_DRAWSKY) != 0))
		return;

	GetUpRight(pnormal, up, right);

	right = right.Normalize();
	up = up.Normalize();

	int xsize = texture.xsize;
	int ysize = texture.ysize;

	float texc_orig_x = DotProduct(endpos, right);
	float texc_orig_y = DotProduct(endpos, up);

	glpoly_t* p = surf->polys;
	float* v = p->verts[0];

	dverts1.resize(p->numverts);
	dverts2.resize(p->numverts);

	for (int j = 0; j < p->numverts; j++, v += VERTEXSIZE)
	{
		dverts1[j].x = v[0];
		dverts1[j].y = v[1];
		dverts1[j].z = v[2];
	}

	int nv;
	Vector planepoint;
	VectorMASSE(endpos, -xsize, right, planepoint);
	nv = ClipPolygonByPlane(dverts1, right, planepoint, dverts2);

	VectorMASSE(endpos, xsize, right, planepoint);
	nv = ClipPolygonByPlane(dverts2, right * -1, planepoint, dverts1);

	VectorMASSE(endpos, -ysize, up, planepoint);
	nv = ClipPolygonByPlane(dverts1, up, planepoint, dverts2);

	VectorMASSE(endpos, ysize, up, planepoint);
	nv = ClipPolygonByPlane(dverts2, up * -1, planepoint, dverts1);

	if (nv == 0)
		return;

	//pDecal->polys.clear();
	pDecal->polys.push_back(CustomDecalPoly());

	CustomDecalPoly& poly = pDecal->polys.back();
	poly.verts.reserve(nv);

	for (int j = 0; j < nv; j++)
	{
		float texc_x = (DotProduct(dverts1[j], right) - texc_orig_x) / xsize;
		float texc_y = (DotProduct(dverts1[j], up) - texc_orig_y) / ysize;

		poly.verts.push_back(CustomDecalVert());

		poly.verts.back().texcoord[0] = (texc_x + 1) / 2;
		poly.verts.back().texcoord[1] = (texc_y + 1) / 2;
		poly.verts.back().position = dverts1[j];
	}

	poly.surface = surf;
	poly.entity = pEntity;
}

/*
====================
CreateCachedDecals

====================
*/
void CBSPRenderer::CreateCachedDecals()
{
	for (auto& decal : gPropManager.m_vectorDecals)
	{
		pmtrace_t pTrace;
		gEngfuncs.pEventAPI->EV_SetTraceHull(2);

		// Z Axis
		gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos + Vector(0, 0, 2), decal.pos - Vector(0, 0, 2), PM_WORLD_ONLY, -2, &pTrace);

		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos - Vector(0, 0, 2), decal.pos + Vector(0, 0, 2), PM_WORLD_ONLY, -2, &pTrace);

		// Y Axis
		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos + Vector(0, 2, 0), decal.pos - Vector(0, 2, 0), PM_WORLD_ONLY, -2, &pTrace);

		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos - Vector(0, 2, 0), decal.pos + Vector(0, 2, 0), PM_WORLD_ONLY, -2, &pTrace);

		// X Axis
		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos + Vector(2, 0, 0), decal.pos - Vector(2, 0, 0), PM_WORLD_ONLY, -2, &pTrace);

		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			gEngfuncs.pEventAPI->EV_PlayerTrace(decal.pos - Vector(2, 0, 0), decal.pos + Vector(2, 0, 0), PM_WORLD_ONLY, -2, &pTrace);

		if (pTrace.fraction == 1 || pTrace.fraction == 0)
			pTrace.plane.normal = Vector(0, 0, 1);

		CreateDecal(decal.pos, pTrace.plane.normal, decal.name, decal.persistent);
	}

	for (const auto& cachedElem : m_vectorMsgCache)
	{
		CreateDecal(cachedElem.pos, cachedElem.normal, cachedElem.name, cachedElem.persistent);
	}

	gPropManager.m_vectorDecals.clear();
}

/*
====================
DrawSingleDecal

====================
*/
void CBSPRenderer::DrawSingleDecal(const CustomDecal& decal)
{
	Bind2DTexture(GL_TEXTURE0_ARB, m_mapDecalTexGroups[decal.textureBinding.decalGroup][decal.textureBinding.decalGroupMember].gl_texid);

	for (const auto& poly : decal.polys)
	{
		if (poly.surface->visframe != m_iFrameCount)
			continue;

		if (poly.entity != nullptr)
		{
			if (IsEntityMoved(poly.entity) != 0)
			{
				glPushMatrix();
				poly.entity->angles[0] = -poly.entity->angles[0]; // stupid quake bug
				R_RotateForEntity(poly.entity);
				poly.entity->angles[0] = -poly.entity->angles[0]; // stupid quake bug
			}
		}

		glBegin(GL_POLYGON);
		for (const auto& vert : poly.verts)
		{
			glTexCoord2f(vert.texcoord[0], vert.texcoord[1]);
			glVertex3fv(vert.position);
		}
		glEnd();

		if (m_pCvarWireFrame->value != 0.0f)
		{
			glDisable(GL_TEXTURE_2D);
			glLineWidth(1);
			glColor4f(0.0, 1.0, 1.0, 1.0);

			SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);

			if (m_pCvarWireFrame->value >= 2)
			{
				if (gHUD.m_pFogSettings.active && !m_bSecondPassNeeded)
					glDisable(GL_FOG);
			}

			for (size_t j = 2; j < poly.verts.size(); j++)
			{
				glBegin(GL_LINE_STRIP);
				glVertex3fv(poly.verts[0].position);
				glVertex3fv(poly.verts[j - 1].position);
				glVertex3fv(poly.verts[j].position);
				glVertex3fv(poly.verts[0].position);
				glEnd();
			}

			if (m_pCvarWireFrame->value >= 2)
			{
				if (gHUD.m_pFogSettings.active && !m_bSecondPassNeeded)
					glEnable(GL_FOG);
			}

			glEnable(GL_TEXTURE_2D);
			glColor4f(GL_ONE, GL_ZERO, GL_ONE, GL_ONE);
		}

		if ((poly.entity != nullptr) && (IsEntityMoved(poly.entity) != 0))
			glPopMatrix();
	}
}

/*
====================
DrawDecals

====================
*/
void CBSPRenderer::DrawDecals()
{
	CreateCachedDecals();

	if (m_vectorDecals.empty() && m_vectorStaticDecals.empty())
		return;

	ResetCache();

	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_FALSE);

	glEnable(GL_BLEND);
	glBlendFunc(GL_DST_COLOR, GL_SRC_COLOR);

	glPolygonOffset(-1, -1);
	glEnable(GL_POLYGON_OFFSET_FILL);

	glEnable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0.1);

	SetTexEnvs(ENVSTATE_REPLACE);
	glActiveTextureARB(GL_TEXTURE0_ARB);

	if (gHUD.m_pFogSettings.active && (m_pCvarWorldShaders->value != 0.0f) && m_bShaderSupport)
	{
		glDisable(GL_FOG);
		m_decalShader.Bind();
	}
	else if (gHUD.m_pFogSettings.active)
	{
		glDisable(GL_FOG);
	}

	for (const auto& decal : m_vectorDecals)
		DrawSingleDecal(decal);

	for (const auto& decalStatic : m_vectorStaticDecals)
		DrawSingleDecal(decalStatic);

	glDisable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0);
	glDepthMask(GL_TRUE);

	glDisable(GL_BLEND);
	glColor4f(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
	glDisable(GL_POLYGON_OFFSET_FILL);

	if (gHUD.m_pFogSettings.active && (m_pCvarWorldShaders->value != 0.0f) && m_bShaderSupport)
	{
		CGLSLShader::Unbind();
		glEnable(GL_FOG);
	}
	else if (gHUD.m_pFogSettings.active)
	{
		glEnable(GL_FOG);
	}
}

/*
====================
MsgCustomDecal

====================
*/
int CBSPRenderer::MsgCustomDecal(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	Vector pos, normal;
	pos.x = READ_COORD();
	pos.y = READ_COORD();
	pos.z = READ_COORD();
	normal.x = READ_COORD();
	normal.y = READ_COORD();
	normal.z = READ_COORD();

	CreateDecal(pos, normal, READ_STRING(), READ_BYTE());
	return 1;
}

/*
====================
DeleteDecals

====================
*/
void CBSPRenderer::DeleteDecals()
{
	m_vectorDecals.clear();
	m_vectorStaticDecals.clear();
}

/*
====================
SetDynLightBBox

====================
*/
void CBSPRenderer::SetDynLightBBox()
{
	m_vDLightMins[0] = m_vCurDLightOrigin[0] - m_pCurrentDynLight->radius;
	m_vDLightMins[1] = m_vCurDLightOrigin[1] - m_pCurrentDynLight->radius;
	m_vDLightMins[2] = m_vCurDLightOrigin[2] - m_pCurrentDynLight->radius;
	m_vDLightMaxs[0] = m_vCurDLightOrigin[0] + m_pCurrentDynLight->radius;
	m_vDLightMaxs[1] = m_vCurDLightOrigin[1] + m_pCurrentDynLight->radius;
	m_vDLightMaxs[2] = m_vCurDLightOrigin[2] + m_pCurrentDynLight->radius;
}

/*
====================
CullDynLightBBox

====================
*/
int CBSPRenderer::CullDynLightBBox(Vector mins, Vector maxs)
{
	if (mins[0] > m_vDLightMaxs[0])
		return TRUE;

	if (mins[1] > m_vDLightMaxs[1])
		return TRUE;

	if (mins[2] > m_vDLightMaxs[2])
		return TRUE;

	if (maxs[0] < m_vDLightMins[0])
		return TRUE;

	if (maxs[1] < m_vDLightMins[1])
		return TRUE;

	if (maxs[2] < m_vDLightMins[2])
		return TRUE;

	return FALSE;
}

/*
====================
SetupDynLight

====================
*/
void CBSPRenderer::SetupDynLight()
{
	glBlendFunc(GL_ONE, GL_ONE);
	glColor3fv(m_pCurrentDynLight->color);

	m_bLightCubeShadow = false;

	SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_MUL_PREV_CONST);

	// 3d attenuation texture
	glActiveTextureARB(GL_TEXTURE0_ARB);
	glDisable(GL_TEXTURE_2D);
	glEnable(GL_TEXTURE_3D);
	glBindTexture(GL_TEXTURE_3D, m_iAtten3DPoint);

	float r = 1 / (m_pCurrentDynLight->radius * 2);
	GLfloat planeS[] = {r, 0, 0, -m_vCurDLightOrigin[0] * r + 0.5f};
	GLfloat planeT[] = {0, r, 0, -m_vCurDLightOrigin[1] * r + 0.5f};
	GLfloat planeR[] = {0, 0, r, -m_vCurDLightOrigin[2] * r + 0.5f};

	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
	glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
	glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_R, GL_EYE_PLANE, planeR);
	glEnable(GL_TEXTURE_GEN_S);
	glEnable(GL_TEXTURE_GEN_T);
	glEnable(GL_TEXTURE_GEN_R);

	// light color (bind dummy texture)
	glActiveTextureARB(GL_TEXTURE1_ARB);
	Bind2DTexture(GL_TEXTURE1_ARB, m_iLightDummy);

	if (m_bDynLightShader && m_pCvarLightShader->value >= 1)
	{
		SetupDynLightShader(false);

		if (m_pCurrentDynLight->cubeshadow)
		{
			glEnable(GL_TEXTURE_CUBE_MAP);
			glBindTexture(GL_TEXTURE_CUBE_MAP, m_pCurrentDynLight->depthcube);
			m_bLightCubeShadow = true;
		}

		return;
	}

	if (m_pCurrentDynLight->cubeshadow)
	{
		// Point light shadow map. The shader samples the 3D attenuation texture on unit 0
		// and the cube depth map on unit 1, the vertex stage stays fixed function.
		glEnable(GL_TEXTURE_CUBE_MAP);
		glBindTexture(GL_TEXTURE_CUBE_MAP, m_pCurrentDynLight->depthcube);

		m_bLightCubeShadow = true;

		m_pointShadowShader.Bind();
		m_pointShadowShader.SetUniform1f(m_pointShadowShader.GetUniform("lightradius"), m_pCurrentDynLight->radius);
		m_pointShadowShader.SetUniform1f(m_pointShadowShader.GetUniform("shadowbias"), (0.35f + (m_pCurrentDynLight->radius * 0.0015f)) * m_pCvarShadowBias->value);
		m_pointShadowShader.SetUniform1f(m_pointShadowShader.GetUniform("shadowsoftness"), m_pCvarShadowSoftness->value);
		m_pointShadowShader.SetUniform1f(m_pointShadowShader.GetUniform("shadowfilter"), (m_pCvarPCFShadows->value >= 1) ? 1.0f : 0.0f);
	}
}

/*
====================
SetupDynLightShader

Binds the bump and specular program for the current light. The fixed function texgen
setup has to be done by the caller, this only takes over the texture units that the
legacy path used for other things and feeds it the shading parameters.

unit 0 keeps the 3D attenuation coordinates, unit 1 becomes the gloss map (its texture
coordinates carry the diffuse UV), unit 2 is the cube shadow map and unit 3 is the normal
map (its texture coordinates carry the world space vertex normal).
====================
*/
void CBSPRenderer::SetupDynLightShader(bool bSpot)
{
	CGLSLShader& shader = bSpot ? m_dynSpotShader : m_dynLightShader;

	m_bDynLightShaderActive = true;
	m_bLightCubeShadow = false;

	shader.Bind();

	shader.SetUniform1f(shader.GetUniform("lightradius"), m_pCurrentDynLight->radius);
	shader.SetUniform1f(shader.GetUniform("specularpower"), (m_pCvarSpecularPower->value > 1) ? m_pCvarSpecularPower->value : 1.0f);
	shader.SetUniform1f(shader.GetUniform("specularscale"), m_pCvarSpecular->value);
	shader.SetUniform1f(shader.GetUniform("spotdebug"), m_pCvarSpotDebug->value);
	shader.SetUniform1f(shader.GetUniform("usebump"), (m_pCvarBump->value >= 1) ? 1.0f : 0.0f);
	shader.SetUniform3f(shader.GetUniform("campos"), m_vRenderOrigin[0], m_vRenderOrigin[1], m_vRenderOrigin[2]);

	if (bSpot)
	{
		const float flSize = tan((M_PI / 360) * m_pCurrentDynLight->cone_size);
		int bReversed = IsPitchReversed(m_pCurrentDynLight->angles[PITCH]);
		Vector vTarget = m_vCurDLightOrigin + (m_vCurSpotForward * m_pCurrentDynLight->radius);

		Vector vZ = m_vCurDLightOrigin - vTarget;
		VectorNormalize(vZ);

		Vector vUp(0, 0, (bReversed != 0) ? -1.0f : 1.0f);
		Vector vX(vUp[1] * vZ[2] - vUp[2] * vZ[1], -vUp[0] * vZ[2] + vUp[2] * vZ[0], vUp[0] * vZ[1] - vUp[1] * vZ[0]);
		VectorNormalize(vX);

		Vector vY(vZ[1] * vX[2] - vZ[2] * vX[1], -vZ[0] * vX[2] + vZ[2] * vX[0], vZ[0] * vX[1] - vZ[1] * vX[0]);
		VectorNormalize(vY);

		shader.SetUniform3f(shader.GetUniform("lightpos"), m_vCurDLightOrigin[0], m_vCurDLightOrigin[1], m_vCurDLightOrigin[2]);
		shader.SetUniform3f(shader.GetUniform("spotx"), vX[0], vX[1], vX[2]);
		shader.SetUniform3f(shader.GetUniform("spoty"), vY[0], vY[1], vY[2]);
		shader.SetUniform3f(shader.GetUniform("spotz"), vZ[0], vZ[1], vZ[2]);
		shader.SetUniform1f(shader.GetUniform("spotflsize"), flSize);
		shader.SetUniform1f(shader.GetUniform("shadowsize"), m_pCvarShadowSoftness->value);

		m_iMaterialNormalUnit = 3;
		m_iMaterialGlossUnit = 1;

		// Cookie on unit 0
		glActiveTextureARB(GL_TEXTURE0_ARB);
		Bind2DTexture(GL_TEXTURE0_ARB, m_pCurrentDynLight->textureindex);

		// Unit 1 is the 1D attenuation in the legacy path. Take it over for the gloss map
		// and let the raw diffuse texture coordinates through instead of the texgen ones.
		glActiveTextureARB(GL_TEXTURE1_ARB);
		glDisable(GL_TEXTURE_GEN_S);
		glDisable(GL_TEXTURE_GEN_T);
		glDisable(GL_TEXTURE_GEN_R);
		glDisable(GL_TEXTURE_1D);
		glEnable(GL_TEXTURE_2D);

		// Shadow map on unit 2
		glActiveTextureARB(GL_TEXTURE2_ARB);
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, m_bLightShadow ? m_pCurrentDynLight->depth : m_iDefaultShadowMap);
	}
	else
	{
		shader.SetUniform3f(shader.GetUniform("lightpos"), m_vCurDLightOrigin[0], m_vCurDLightOrigin[1], m_vCurDLightOrigin[2]);
		shader.SetUniform1f(shader.GetUniform("shadowbias"), (0.35f + (m_pCurrentDynLight->radius * 0.0015f)) * m_pCvarShadowBias->value);
		shader.SetUniform1f(shader.GetUniform("shadowsoftness"), m_pCvarShadowSoftness->value);
		shader.SetUniform1f(shader.GetUniform("shadowfilter"), (m_pCvarPCFShadows->value >= 1) ? 1.0f : 0.0f);

		m_iMaterialNormalUnit = 3;
		m_iMaterialGlossUnit = 1;

		// Shadow cube on unit 2
		glActiveTextureARB(GL_TEXTURE2_ARB);
		glEnable(GL_TEXTURE_CUBE_MAP);
		glBindTexture(GL_TEXTURE_CUBE_MAP, m_pCurrentDynLight->cubeshadow ? m_pCurrentDynLight->depthcube : m_iDefaultShadowCube);
	}

	// Unit 1 carries the diffuse UV in its texture coordinates, unit 3 the world normal.
	// Both units must have GL_TEXTURE_2D enabled: some drivers return black from a sampler
	// on a disabled unit, which would turn the normal map into garbage.
	glActiveTextureARB(GL_TEXTURE1_ARB);
	glEnable(GL_TEXTURE_2D);

	glActiveTextureARB(GL_TEXTURE3_ARB);
	glEnable(GL_TEXTURE_2D);

	glClientActiveTextureARB(GL_TEXTURE1_ARB);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glTexCoordPointer(2, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, texcoord));

	glClientActiveTextureARB(GL_TEXTURE3_ARB);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glTexCoordPointer(3, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, normal));

	glClientActiveTextureARB(GL_TEXTURE0_ARB);

	// Identity texture matrices on both, the raw attributes are wanted
	glActiveTextureARB(GL_TEXTURE3_ARB);
	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);

	glActiveTextureARB(GL_TEXTURE1_ARB);
	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);

	glActiveTextureARB(GL_TEXTURE0_ARB);

	// Default material, surfaces without their own maps get flat normals and no gloss
	Bind2DTexture(GL_TEXTURE0_ARB + m_iMaterialNormalUnit, m_iDefaultNormalMap);
	Bind2DTexture(GL_TEXTURE0_ARB + m_iMaterialGlossUnit, m_iDefaultGlossMap);
}

/*
====================
FinishDynLightShader

====================
*/
void CBSPRenderer::FinishDynLightShader()
{
	m_bDynLightShaderActive = false;

	CGLSLShader::Unbind();

	glActiveTextureARB(GL_TEXTURE2_ARB);
	glDisable(GL_TEXTURE_CUBE_MAP);

	glClientActiveTextureARB(GL_TEXTURE3_ARB);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);

	// Leave unit 3 switched off. The base and detail passes still run through the fixed
	// function multitexture combiner, and an enabled unit 3 holding the normal map was
	// tinting every world surface blue.
	glActiveTextureARB(GL_TEXTURE3_ARB);
	glDisable(GL_TEXTURE_2D);

	glClientActiveTextureARB(GL_TEXTURE0_ARB);
	glActiveTextureARB(GL_TEXTURE0_ARB);
}

/*
====================
DrawWorldFirstPass

Draws the world once with the bump applied, before any dynamic light is added. Reads the
baked lightmap as attenuation and the stored light array for the bump direction, so faces
outside every light volume still get bump mapped. Returns false to let the caller fall back
to the fixed function pass.
====================
*/
bool CBSPRenderer::DrawWorldFirstPass()
{
	if (!m_bWorldBumpPass || m_pCvarWorldBump->value < 1.0f || m_pCvarWorldShaders->value <= 0.0f)
		return false;

	if (!m_bShaderSupport || m_pCurrentEntity == nullptr)
		return false;

	// Nearest live lights give the bump its direction
	float flLightData[16];
	int iNumLights = 0;

	cl_dlight_t* dl = m_pDynLights;
	float time = gEngfuncs.GetClientTime();

	for (int i = 0; i < MAX_DYNLIGHTS && iNumLights < 4; i++, dl++)
	{
		if (dl->die < time || dl->radius == 0.0f)
			continue;

		// Point lights only. Spot lights, the flashlight in particular, must not change the
		// bump of the static pass, their bump belongs to the dynamic light pass.
		if (dl->cone_size != 0.0f)
			continue;

		flLightData[iNumLights * 4 + 0] = dl->origin[0];
		flLightData[iNumLights * 4 + 1] = dl->origin[1];
		flLightData[iNumLights * 4 + 2] = dl->origin[2];
		flLightData[iNumLights * 4 + 3] = dl->radius;
		iNumLights++;
	}

	m_worldBumpShader.Bind();
	m_worldBumpShader.SetUniform1f(m_worldBumpShader.GetUniform("lightcount"), (float)iNumLights);
	m_worldBumpShader.SetUniform1f(m_worldBumpShader.GetUniform("bumpstrength"), (m_pCvarBump->value > 1.0f) ? 1.0f : m_pCvarBump->value);
	Vector vecSun(0.35f, 0.35f, 0.87f);

	if (m_pCvarSkyDir != nullptr)
		sscanf(m_pCvarSkyDir->string, "%f %f %f", &vecSun[0], &vecSun[1], &vecSun[2]);

	if (VectorNormalize(vecSun) == 0.0f)
		vecSun = Vector(0.35f, 0.35f, 0.87f);

	m_worldBumpShader.SetUniform3f(m_worldBumpShader.GetUniform("sundir"), vecSun[0], vecSun[1], vecSun[2]);
	m_worldBumpShader.SetUniform1f(m_worldBumpShader.GetUniform("skystrength"), m_pCvarSkyStrength->value);

	m_worldBumpShader.SetUniform4fv(m_worldBumpShader.GetUniform("lightdata"), iNumLights, flLightData);

	Bind2DTexture(GL_TEXTURE0_ARB, m_iEngineLightmapIndex);

	glDisable(GL_BLEND);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_TRUE);
	glEnable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0.5);

	// Unit 2 texgen produces the world position, unit 3 carries the world normal
	glActiveTextureARB(GL_TEXTURE2_ARB);
	glEnable(GL_TEXTURE_2D);

	GLfloat planeS[] = {1.0f, 0.0f, 0.0f, 0.0f};
	GLfloat planeT[] = {0.0f, 1.0f, 0.0f, 0.0f};
	GLfloat planeR[] = {0.0f, 0.0f, 1.0f, 0.0f};

	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
	glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
	glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_R, GL_EYE_PLANE, planeR);

	glEnable(GL_TEXTURE_GEN_S);
	glEnable(GL_TEXTURE_GEN_T);
	glEnable(GL_TEXTURE_GEN_R);

	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);

	glClientActiveTextureARB(GL_TEXTURE3_ARB);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glTexCoordPointer(3, GL_FLOAT, sizeof(brushvertex_t), OFFSET(brushvertex_t, normal));
	glClientActiveTextureARB(GL_TEXTURE0_ARB);

	glActiveTextureARB(GL_TEXTURE3_ARB);
	glEnable(GL_TEXTURE_2D);
	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glActiveTextureARB(GL_TEXTURE0_ARB);

	// Both chain lists hold world surfaces, dynlit ones live in the multipass list
	for (int iList = 0; iList < 2; iList++)
	{
		texture_t* pList = (iList == 0) ? m_pNormalTextureList : m_pMultiPassTextureList;

		for (int i = 0; i < m_iNumTextures; i++)
		{
			texture_t* pTexture = TextureAnimation(&pList[i], m_pCurrentEntity->curstate.frame);
			msurface_t* psurface = pList[i].texturechain;

			if (psurface == nullptr)
				continue;

			GLuint uiNormalMap = m_iDefaultNormalMap;
			auto itMaterial = m_mapMaterials.find(pTexture->name);

			if (itMaterial != m_mapMaterials.end() && itMaterial->second.iNormalMap != 0u)
				uiNormalMap = itMaterial->second.iNormalMap;

			Bind2DTexture(GL_TEXTURE1_ARB, pTexture->gl_texturenum);
			Bind2DTexture(GL_TEXTURE2_ARB, uiNormalMap);

			if (pTexture->name[0] == '{')
			{
				glEnable(GL_ALPHA_TEST);
				glAlphaFunc(GL_GREATER, 0.5);
			}
			else
			{
				glDisable(GL_ALPHA_TEST);
			}

			while (psurface != nullptr)
			{
				DrawPolyFromArray(m_pWorld->surfaces, psurface);
				psurface = psurface->texturechain;
			}
		}
	}

	glDisable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0);

	glActiveTextureARB(GL_TEXTURE2_ARB);
	glDisable(GL_TEXTURE_GEN_S);
	glDisable(GL_TEXTURE_GEN_T);
	glDisable(GL_TEXTURE_GEN_R);

	glClientActiveTextureARB(GL_TEXTURE3_ARB);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glClientActiveTextureARB(GL_TEXTURE0_ARB);

	glActiveTextureARB(GL_TEXTURE3_ARB);
	glDisable(GL_TEXTURE_2D);
	glActiveTextureARB(GL_TEXTURE0_ARB);

	CGLSLShader::Unbind();

	return true;
}

/*
====================
BindSurfaceMaterial

====================
*/
void CBSPRenderer::BindSurfaceMaterial(msurface_t* surf)
{
	if (!m_bDynLightShaderActive)
		return;

	GLuint uiNormalMap = m_iDefaultNormalMap;
	GLuint uiGlossMap = m_iDefaultGlossMap;

	// Bump and gloss maps are only applied to worldspawn surfaces. Moving brushes keep the
	// flat normal and no specular, which keeps the light passes cheap and avoids the
	// projection and tangent space problems they have.
	// Materials are looked up by texture name rather than cached in the surface data, so it
	// does not matter in which order textures and lightmaps were loaded.
	if (m_bLightBumpPass && surf != nullptr && surf->texinfo != nullptr && surf->texinfo->texture != nullptr)
	{
		auto itMaterial = m_mapMaterials.find(surf->texinfo->texture->name);

		if (itMaterial != m_mapMaterials.end())
		{
			if (itMaterial->second.iNormalMap != 0u)
				uiNormalMap = itMaterial->second.iNormalMap;

			if (itMaterial->second.iGlossMap != 0u)
				uiGlossMap = itMaterial->second.iGlossMap;
		}
	}

	Bind2DTexture(GL_TEXTURE0_ARB + m_iMaterialNormalUnit, uiNormalMap);
	Bind2DTexture(GL_TEXTURE0_ARB + m_iMaterialGlossUnit, uiGlossMap);
}

/*
====================
FinishDynLight

====================
*/
void CBSPRenderer::FinishDynLight()
{
	if (m_bDynLightShaderActive)
		FinishDynLightShader();

	if (m_bLightCubeShadow)
	{
		CGLSLShader::Unbind();

		glActiveTextureARB(GL_TEXTURE1_ARB);
		glDisable(GL_TEXTURE_CUBE_MAP);

		m_bLightCubeShadow = false;
	}

	glActiveTextureARB(GL_TEXTURE0_ARB);
	glDisable(GL_TEXTURE_3D);
	glEnable(GL_TEXTURE_2D);

	glDisable(GL_TEXTURE_GEN_S);
	glDisable(GL_TEXTURE_GEN_T);
	glDisable(GL_TEXTURE_GEN_R);
}

/*
====================
LightCanShadow

====================
*/
bool CBSPRenderer::LightCanShadow()
{
	if (!m_bShadowSupport)
		return false;

	if (m_pCvarShadows->value < 1)
		return false;

	if (m_pCurrentEntity->angles[0] != 0.0f)
		return false;

	if (m_pCurrentEntity->angles[2] != 0.0f)
		return false;

	if (m_pCurrentDynLight->noshadow != 0)
		return false;

	return true;
}

/*
====================
SetupSpotLight

====================
*/
void CBSPRenderer::SetupSpotLight()
{
	glBlendFunc(GL_ONE, GL_ONE);

	GLfloat planeS1D[4];
	planeS1D[0] = m_vCurSpotForward[0] / m_pCurrentDynLight->radius;
	planeS1D[1] = m_vCurSpotForward[1] / m_pCurrentDynLight->radius;
	planeS1D[2] = m_vCurSpotForward[2] / m_pCurrentDynLight->radius;
	planeS1D[3] = -DotProduct(m_vCurSpotForward, m_vCurDLightOrigin) / m_pCurrentDynLight->radius;

	// enable automatic texture coordinates generation
	GLfloat planeS[] = {1.0, 0.0, 0.0, 0.0};
	GLfloat planeT[] = {0.0, 1.0, 0.0, 0.0};
	GLfloat planeR[] = {0.0, 0.0, 1.0, 0.0};
	GLfloat planeQ[] = {0.0, 0.0, 0.0, 1.0};

	m_bLightShadow = LightCanShadow();
	float flSize = tan((M_PI / 360) * m_pCurrentDynLight->cone_size);
	float flFrustum[] = {2 / (flSize * 2), 0, 0, 0, 0, 2 / (flSize * 2), 0, 0, 0, 0, -1, -1, 0, 0, -2, 0};

	int bReversed = IsPitchReversed(m_pCurrentDynLight->angles[PITCH]);
	Vector vTarget = m_vCurDLightOrigin + (m_vCurSpotForward * m_pCurrentDynLight->radius);

	// setup texture stages
	if (m_bLightShadow)
		SetTexEnvs(ENVSTATE_MUL, ENVSTATE_MUL, ENVSTATE_MUL);
	else
		SetTexEnvs(ENVSTATE_MUL, ENVSTATE_MUL);

	// Set color
	glColor4f(m_pCurrentDynLight->color.x, m_pCurrentDynLight->color.y, m_pCurrentDynLight->color.z, 1.0);

	// spotlight texture
	glActiveTextureARB(GL_TEXTURE0_ARB);
	Bind2DTexture(GL_TEXTURE0_ARB, m_pCurrentDynLight->textureindex);

	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
	glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
	glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_R, GL_EYE_PLANE, planeR);
	glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_Q, GL_EYE_PLANE, planeQ);

	glEnable(GL_TEXTURE_GEN_S);
	glEnable(GL_TEXTURE_GEN_T);
	glEnable(GL_TEXTURE_GEN_R);
	glEnable(GL_TEXTURE_GEN_Q);

	// load texture projection matrix
	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();

	glTranslatef(0.5, 0.5, 0.5);
	glScalef(0.5, 0.5, 0.5);
	glMultMatrixf(flFrustum);

	MyLookAt(m_vCurDLightOrigin[0], m_vCurDLightOrigin[1], m_vCurDLightOrigin[2], vTarget[0], vTarget[1], vTarget[2], 0, 0, (bReversed != 0) ? -1 : 1);
	glMatrixMode(GL_MODELVIEW);

	// attenuation
	glActiveTextureARB(GL_TEXTURE1_ARB);
	glDisable(GL_TEXTURE_2D);
	glEnable(GL_TEXTURE_1D);
	glBindTexture(GL_TEXTURE_1D, m_iAttenuation1DTexture);

	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
	glTexGenfv(GL_S, GL_EYE_PLANE, planeS1D);
	glEnable(GL_TEXTURE_GEN_S);

	if (m_bLightShadow)
	{
		// depth texture
		glActiveTextureARB(GL_TEXTURE2_ARB);
		Bind2DTexture(GL_TEXTURE2_ARB, m_pCurrentDynLight->depth);

		glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
		glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
		glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_R, GL_EYE_PLANE, planeR);
		glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_Q, GL_EYE_PLANE, planeQ);

		glEnable(GL_TEXTURE_GEN_S);
		glEnable(GL_TEXTURE_GEN_T);
		glEnable(GL_TEXTURE_GEN_R);
		glEnable(GL_TEXTURE_GEN_Q);

		// load texture projection matrix
		glMatrixMode(GL_TEXTURE);
		glLoadIdentity();

		glTranslatef(0.5, 0.5, 0.5);
		glScalef(0.5, 0.5, 0.5);

		glMultMatrixf(flFrustum);

	// Keep the world spot shadow matrix so models can be shadowed by it too
	glGetFloatv(GL_TEXTURE_MATRIX, m_flSpotLightMatrix);
		MyLookAt(m_vCurDLightOrigin[0], m_vCurDLightOrigin[1], m_vCurDLightOrigin[2], vTarget[0], vTarget[1], vTarget[2], 0, 0, (bReversed != 0) ? -1 : 1);
		glMatrixMode(GL_MODELVIEW);

		if (m_pCvarPCFShadows->value >= 1 && m_bShadowPCFSupport && !(m_bDynLightShader && m_pCvarLightShader->value >= 1))
		{
			m_shadowShader.Bind();
			m_shadowShader.SetUniform1f(m_shadowShader.GetUniform("shadowsize"), m_pCvarShadowSoftness->value);
		}
	}

	// Bump and specular pass, the texgen coordinates above are what it samples
	if (m_bDynLightShader && m_pCvarLightShader->value >= 1)
		SetupDynLightShader(true);
}

/*
====================
FinishSpotLight

====================
*/
void CBSPRenderer::FinishSpotLight()
{
	if (m_bDynLightShaderActive)
		FinishDynLightShader();

	glActiveTextureARB(GL_TEXTURE0_ARB);
	glMatrixMode(GL_TEXTURE);
	glLoadIdentity();

	glMatrixMode(GL_MODELVIEW);

	glDisable(GL_TEXTURE_GEN_S);
	glDisable(GL_TEXTURE_GEN_T);
	glDisable(GL_TEXTURE_GEN_R);
	glDisable(GL_TEXTURE_GEN_Q);

	glActiveTextureARB(GL_TEXTURE1_ARB);
	glDisable(GL_TEXTURE_1D);
	glEnable(GL_TEXTURE_2D);
	glDisable(GL_TEXTURE_GEN_S);

	if (m_bLightShadow)
	{
		if (m_pCvarPCFShadows->value >= 1 && m_bShadowPCFSupport)
			CGLSLShader::Unbind();

		glActiveTextureARB(GL_TEXTURE2_ARB);
		glMatrixMode(GL_TEXTURE);
		glLoadIdentity();

		glMatrixMode(GL_MODELVIEW);

		glDisable(GL_TEXTURE_GEN_S);
		glDisable(GL_TEXTURE_GEN_T);
		glDisable(GL_TEXTURE_GEN_R);
		glDisable(GL_TEXTURE_GEN_Q);
	}
}


/*
====================
DrawDynamicLightsForDetails

====================
*/
void CBSPRenderer::DrawDynamicLightsForDetails()
{
	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	if (!m_bSecondPassNeeded)
		return;

	if (gHUD.m_pFogSettings.active)
		glDisable(GL_FOG);

	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_EQUAL);

	// Set this
	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);

	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < time || (dl->radius == 0.0f))
			continue;

		m_pCurrentDynLight = dl;
		m_vCurDLightOrigin = m_pCurrentDynLight->origin;

		if (dl->cone_size != 0.0f)
		{
			Vector lightangles = m_pCurrentDynLight->angles;
			FixVectorForSpotlight(lightangles);
			AngleVectors(lightangles, m_vCurSpotForward, nullptr, nullptr);
			SetupSpotLight();
		}
		else
		{
			SetupDynLight();
			SetDynLightBBox();
		}

		detailobject_t* pObject = m_pDetailObjects;
		for (int k = 0; k < m_iNumDetailObjects; k++, pObject++)
		{
			if (pObject->visframe != m_iFrameCount)
				continue;

			if (dl->cone_size != 0.0f)
			{
				if (dl->frustum.CullBox(pObject->mins, pObject->maxs))
					continue;
			}
			else
			{
				if (CullDynLightBBox(pObject->mins, pObject->maxs) != 0)
					continue;
			}

			msurface_t* psurf = m_pDetailObjectSurfaces + pObject->firstsurface;
			for (int i = 0; i < pObject->numsurfaces; i++, psurf++)
			{
				if (psurf->visframe == m_iFrameCount) // visible
				{
					float dot;
					mplane_t* pplane = psurf->plane;
					SSEDotProductSub(&dot, &m_vCurDLightOrigin, &pplane->normal, &pplane->dist);
					if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) ||
						(((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
					{
						if (dot < m_pCurrentDynLight->radius)
							DrawPolyFromArray(m_pDetailObjectSurfaces, psurf);
					}
				}
			}
		}

		if (dl->cone_size != 0.0f)
			FinishSpotLight();
		else
			FinishDynLight();
	}

	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);
}


/*
====================
DrawDynamicLightsForWorld

====================
*/
void CBSPRenderer::DrawDynamicLightsForWorld()
{
	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	if (!m_bSecondPassNeeded)
		return;

	if (gHUD.m_pFogSettings.active)
		glDisable(GL_FOG);

	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_LEQUAL);

	// Set this
	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);

	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < time || (dl->radius == 0.0f))
			continue;

		m_pCurrentDynLight = dl;
		m_vCurDLightOrigin = m_pCurrentDynLight->origin;

		if (dl->cone_size != 0.0f)
		{
			Vector lightangles = m_pCurrentDynLight->angles;
			FixVectorForSpotlight(lightangles);
			AngleVectors(lightangles, m_vCurSpotForward, nullptr, nullptr);
			SetupSpotLight();
		}
		else
		{
			SetupDynLight();
			SetDynLightBBox();
		}

		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(-1.0f, -1.0f);

		RecursiveWorldNodeLight(m_pWorld->nodes);

		glDisable(GL_POLYGON_OFFSET_FILL);

		for (int i = 0; i < m_iNumRenderEntities; i++)
		{
			if ((m_pRenderEntities[i]->curstate.renderfx != 70) && (IsEntityMoved(m_pRenderEntities[i]) == 0) && (IsEntityTransparent(m_pRenderEntities[i]) == 0) && m_pRenderEntities[i]->visframe == m_iFrameCount)
			{
				if (dl->cone_size != 0.0f)
				{
					if (dl->frustum.CullBox(m_pRenderEntities[i]->curstate.mins, m_pRenderEntities[i]->curstate.maxs))
						continue;
				}
				else
				{
					if (CullDynLightBBox(m_pRenderEntities[i]->curstate.mins, m_pRenderEntities[i]->curstate.maxs) != 0)
						continue;
				}

				DrawEntityFacesForLight(m_pRenderEntities[i]);
			}
		}

		if (dl->cone_size != 0.0f)
			FinishSpotLight();
		else
			FinishDynLight();
	}

	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);
}

/*
====================
RecursiveWorldNodeLight

====================
*/
void CBSPRenderer::RecursiveWorldNodeLight(mnode_t* node)
{
	int side;
	float dot;

	if (!m_bMaterialsLoaded)
	{
		LoadMaterials();
		m_bMaterialsLoaded = true;
	}

	m_bLightBumpPass = true;

	if (node->contents == CONTENTS_SOLID)
		return; // solid

	if (node->visframe != m_iVisFrame)
		return;

	// buz: visible surfaces already marked
	if (node->contents < 0)
		return;

	if (m_pCurrentDynLight->cone_size == 0.0f)
	{
		if (CullDynLightBBox(node->minmaxs, node->minmaxs + 3) != 0) // cull from point light bbox
			return;
	}
	else
	{
		if (m_pCurrentDynLight->frustum.CullBox(node->minmaxs, node->minmaxs + 3))
			return;
	}
	// node is just a decision point, so go down the apropriate sides
	// find which side of the node we are on

	mplane_t* plane = node->plane;
	switch (plane->type)
	{
	case PLANE_X:
		dot = m_vCurDLightOrigin[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = m_vCurDLightOrigin[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = m_vCurDLightOrigin[2] - plane->dist;
		break;
	default:
		SSEDotProductSub(&dot, &m_vCurDLightOrigin, &plane->normal, &plane->dist);
		break;
	}

	if (dot >= 0)
		side = 0;
	else
		side = 1;

	// recurse down the children, front side first
	RecursiveWorldNodeLight(node->children[side]);

	// draw stuff
	int c = node->numsurfaces;
	if (c != 0)
	{
		msurface_t* surf = m_pWorld->surfaces + node->firstsurface;

		if (dot < 0 - BACKFACE_EPSILON)
			side = SURF_PLANEBACK;
		else if (dot > BACKFACE_EPSILON)
			side = 0;

		for (; c != 0; c--, surf++)
		{
			if (surf->visframe != m_iFrameCount)
				continue;

			if ((surf->flags & SURF_DRAWTURB) != 0)
				continue;

			if ((surf->flags & SURF_DRAWSKY) != 0)
				continue;

			// don't backface underwater surfaces, because they warp
			if (((surf->flags & SURF_UNDERWATER) == 0) && (((dot < 0) ^ !((surf->flags & SURF_PLANEBACK) == 0)) != 0))
				continue; // wrong side

			mplane_t* pplane = surf->plane;
			SSEDotProductSub(&dot, &m_vCurDLightOrigin, &surf->plane->normal, &surf->plane->dist);

			if (dot < m_pCurrentDynLight->radius)
			{
				BindSurfaceMaterial(surf);
				DrawPolyFromArray(m_pWorld->surfaces, surf);
			}
		}
	}

	// recurse down the back side
	RecursiveWorldNodeLight(node->children[side == 0]);
}

/*
====================
DynamicLighted

====================
*/
bool CBSPRenderer::DynamicLighted(const Vector& vmins, const Vector& vmaxs)
{
	if (!m_bSecondPassNeeded)
		return false;

	if (IsEntityTransparent(m_pCurrentEntity) != 0)
		return false;

	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	for (int i = 0; i < MAX_DYNLIGHTS; i++)
	{
		if (dl[i].die < time || (dl[i].radius == 0.0f))
			continue;

		m_pCurrentDynLight = &dl[i];
		m_vCurDLightOrigin = m_pCurrentDynLight->origin;

		if (m_pCurrentDynLight->cone_size != 0.0f)
		{
			if (m_pCurrentDynLight->frustum.CullBox(vmins, vmaxs))
				continue;
		}
		else
		{
			SetDynLightBBox();
			if (CullDynLightBBox(vmins, vmaxs) != 0)
				continue;
		}

		return true;
	}

	return false;
}

/*
====================
DrawDynamicLightsForEntity

====================
*/
void CBSPRenderer::DrawDynamicLightsForEntity(cl_entity_t* pEntity)
{
	Vector mins, maxs;
	int rotated;

	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return;

	if (!m_bSecondPassNeeded)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	if ((pEntity->angles[0] != 0.0f) || (pEntity->angles[1] != 0.0f) || (pEntity->angles[2] != 0.0f))
	{
		rotated = 1;
		for (int i = 0; i < 3; i++)
		{
			mins[i] = -pEntity->model->radius;
			maxs[i] = +pEntity->model->radius;
		}
	}
	else
	{
		rotated = 0;
		mins = pEntity->model->mins;
		maxs = pEntity->model->maxs;
	}

	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	if (gHUD.m_pFogSettings.active)
		glDisable(GL_FOG);

	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_LEQUAL);

	for (int l = 0; l < MAX_DYNLIGHTS; l++, dl++)
	{
		Vector temp, forward, right, up;

		if (dl->die < time || (dl->radius == 0.0f))
			continue;

		m_pCurrentDynLight = dl;

		m_vCurDLightOrigin = m_pCurrentDynLight->origin - pEntity->origin;
		if (rotated != 0)
		{
			AngleVectors(pEntity->angles, forward, right, up);

			temp = m_vCurDLightOrigin;
			m_vCurDLightOrigin[0] = DotProduct(temp, forward);
			m_vCurDLightOrigin[1] = -DotProduct(temp, right);
			m_vCurDLightOrigin[2] = DotProduct(temp, up);
		}

		if (m_pCurrentDynLight->cone_size != 0.0f)
		{
			Vector tmins, tmaxs;
			tmins = mins + m_pCurrentEntity->origin;
			tmaxs = maxs + m_pCurrentEntity->origin;

			if (m_pCurrentDynLight->frustum.CullBox(tmins, tmaxs))
				continue;

			AngleVectors(m_pCurrentDynLight->angles, m_vCurSpotForward, nullptr, nullptr);
			if (rotated != 0)
			{
				temp = m_vCurSpotForward;
				m_vCurSpotForward[0] = DotProduct(temp, forward);
				m_vCurSpotForward[1] = -DotProduct(temp, right);
				m_vCurSpotForward[2] = DotProduct(temp, up);
			}

			SetupSpotLight();
		}
		else
		{

			SetDynLightBBox();
			if (CullDynLightBBox(mins, maxs) != 0)
				continue;

			SetupDynLight();
		}

		DrawEntityFacesForLight(pEntity);

		if (dl->cone_size != 0.0f)
			FinishSpotLight();
		else
			FinishDynLight();
	}

	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);
}

/*
====================
DrawEntityFacesForLight

====================
*/
void CBSPRenderer::DrawEntityFacesForLight(cl_entity_t* pEntity)
{
	// Moving brushes never use bump or gloss maps, only worldspawn does
	m_bLightBumpPass = false;

	float dot;
	msurface_t* psurf = &m_pWorld->surfaces[pEntity->model->firstmodelsurface];
	for (int i = 0; i < pEntity->model->nummodelsurfaces; i++, psurf++)
	{
		if ((psurf->flags & SURF_DRAWTURB) != 0)
			continue;

		if ((psurf->flags & SURF_DRAWSKY) != 0)
			continue;

		if (psurf->visframe == m_iFrameCount) // visible
		{
			mplane_t* pplane = psurf->plane;
			SSEDotProductSub(&dot, &m_vCurDLightOrigin, &pplane->normal, &pplane->dist);
			if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) ||
				(((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
			{
				if (dot < m_pCurrentDynLight->radius)
				{
					BindSurfaceMaterial(psurf);
					DrawPolyFromArray(m_pWorld->surfaces, psurf);
				}
			}
		}
	}
}

/*
====================
InitSky

====================
*/
void CBSPRenderer::InitSky()
{
	m_bDrawSky = true;
	//if (m_strSkyName[0] == 0)
	if (m_strSkyName.empty() || m_strSkyName[0] == 0)
	{
		m_bDrawSky = false;
		return;
	}

	static const char* szSkySuffixes[] = {"lf", "bk", "rt", "ft", "dn", "up"};

	for (int i = 0; i < 6; i++)
	{
		//sprintf(szPathL, "gfx/env/%s%s_large.dds", m_strSkyName, szSkySuffixes[i]);
		//sprintf(szPathS, "gfx/env/%s%s.tga", m_szSkyName, szSkySuffixes[i]);

		const std::string szPathL("gfx/env/" + m_strSkyName + szSkySuffixes[i] + "_large.dds");
		const std::string szPathS("gfx/env/" + m_strSkyName + szSkySuffixes[i] + ".tga");

		cl_texture_t* pTexture = gTextureLoader.LoadTexture(szPathL, FALSE, false, true);

		if (pTexture != nullptr)
		{
			m_iSkyTextures[i] = pTexture->iIndex;
		}
		else
		{
			pTexture = gTextureLoader.LoadTexture(szPathS, FALSE, true, true);

			if (pTexture == nullptr)
			{
				m_bDrawSky = false;
				return;
			}

			m_iSkyTextures[i] = pTexture->iIndex;
		}

		// ALWAYS Bind
		glBindTexture(GL_TEXTURE_2D, pTexture->iIndex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
};


/*
====================
DrawSky

====================
*/
void CBSPRenderer::DrawSky()
{
	fog_settings_t pSaved;
	static float projection[16];

	if (!m_bDrawSky)
		return;

	if (gHUD.m_pSkyFogSettings.active)
	{
		memcpy(&pSaved, &gHUD.m_pFogSettings, sizeof(fog_settings_t));
		memcpy(&gHUD.m_pFogSettings, &gHUD.m_pSkyFogSettings, sizeof(fog_settings_t));
		gHUD.m_pFogSettings.end = gHUD.m_pFogSettings.end / m_fSkySpeed;
		gHUD.m_pFogSettings.start = gHUD.m_pFogSettings.start / m_fSkySpeed;
		ClearToFogColor();
		RenderFog();
	}

	if (gHUD.m_pFogSettings.active)
	{
		if (!gHUD.m_pFogSettings.affectsky)
			glDisable(GL_FOG);
	}

	if (m_bMirroring)
	{
		glMatrixMode(GL_PROJECTION);
		glGetFloatv(GL_PROJECTION_MATRIX, projection);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);
	}

	if (!gHUD.m_pFogSettings.affectsky || !gHUD.m_pFogSettings.active)
	{
		glDisable(GL_BLEND);
		glDepthMask(GL_FALSE);
		glDepthFunc(GL_LEQUAL);

		SetTexEnvs(ENVSTATE_REPLACE, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);

		Vector m_vPoints[8];
		m_vPoints[0] = m_vRenderOrigin + Vector(0, -10, 0) - Vector(10, 0, 0) + Vector(0, 0, -10);
		m_vPoints[1] = m_vRenderOrigin + Vector(0, -10, 0) + Vector(10, 0, 0) + Vector(0, 0, -10);
		m_vPoints[2] = m_vRenderOrigin - Vector(0, -10, 0) + Vector(10, 0, 0) + Vector(0, 0, -10);
		m_vPoints[3] = m_vRenderOrigin - Vector(0, -10, 0) - Vector(10, 0, 0) + Vector(0, 0, -10);
		m_vPoints[4] = m_vRenderOrigin + Vector(0, -10, 0) - Vector(10, 0, 0) - Vector(0, 0, -10);
		m_vPoints[5] = m_vRenderOrigin + Vector(0, -10, 0) + Vector(10, 0, 0) - Vector(0, 0, -10);
		m_vPoints[6] = m_vRenderOrigin - Vector(0, -10, 0) + Vector(10, 0, 0) - Vector(0, 0, -10);
		m_vPoints[7] = m_vRenderOrigin - Vector(0, -10, 0) - Vector(10, 0, 0) - Vector(0, 0, -10);

		int m_iIDs[6][4] = {
			{1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7},
			{0, 1, 5, 4}, {2, 1, 0, 3}, {7, 4, 5, 6}};

		glDepthMask(GL_FALSE);
		for (int i = 0; i < 6; i++)
		{
			Bind2DTexture(GL_TEXTURE0_ARB, m_iSkyTextures[i]);
			glBegin(GL_POLYGON);
			glTexCoord2i(0, 1);
			glVertex3fv(m_vPoints[m_iIDs[i][0]]);
			glTexCoord2i(1, 1);
			glVertex3fv(m_vPoints[m_iIDs[i][1]]);
			glTexCoord2i(1, 0);
			glVertex3fv(m_vPoints[m_iIDs[i][2]]);
			glTexCoord2i(0, 0);
			glVertex3fv(m_vPoints[m_iIDs[i][3]]);
			glEnd();
		}
		glDepthMask(GL_TRUE);
	}

	if (gHUD.m_pFogSettings.active)
		glEnable(GL_FOG);

	// Render all skybox solid ents
	EnableVertexArray();
	for (int i = 0; i < m_iNumRenderEntities; i++)
	{
		if (m_pRenderEntities[i]->curstate.renderfx == 70)
			DrawBrushModel(m_pRenderEntities[i], false);
	}

	ResetRenderer();
	DisableVertexArray();

	// Render all skybox prop entities
	gPropManager.RenderSkyProps();

	// Clear depth buffer for the final time
	glClear(GL_DEPTH_BUFFER_BIT);

	if (gHUD.m_pSkyFogSettings.active)
	{
		memcpy(&gHUD.m_pFogSettings, &pSaved, sizeof(fog_settings_t));
		RenderFog();
	}

	if (m_bMirroring)
	{
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadMatrixf(projection);

		glMatrixMode(GL_MODELVIEW);
	}
};

/*
====================
CL_AllocDLight

====================
*/
cl_dlight_t* CBSPRenderer::CL_AllocDLight(int key)
{
	int i;
	cl_dlight_t* dl;
	float time = gEngfuncs.GetClientTime();

	// first look for an exact key match
	if (key != 0)
	{
		dl = m_pDynLights;
		for (i = 0; i < MAX_DYNLIGHTS; i++, dl++)
		{
			if (dl->key == key)
			{
				GLuint idepth = dl->depth;
				memset(dl, 0, sizeof(*dl));
				dl->key = key;
				dl->depth = idepth;
				return dl;
			}
		}
	}

	// then look for anything else
	dl = m_pDynLights;
	for (i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < time)
		{
			GLuint idepth = dl->depth;
			memset(dl, 0, sizeof(*dl));
			dl->key = key;
			dl->depth = idepth;
			return dl;
		}
	}

	dl = &m_pDynLights[0];
	GLuint idepth = dl->depth;
	memset(dl, 0, sizeof(*dl));
	dl->key = key;
	dl->depth = idepth;
	return dl;
}

/*
====================
DecayLights

====================
*/
void CBSPRenderer::DecayLights()
{
	static float lasttime = 0;

	float time = gEngfuncs.GetClientTime();
	float frametime = time - lasttime;

	if (frametime > 1)
		frametime = 1;

	if (frametime < 0)
		frametime = 0;

	lasttime = time;

	cl_dlight_t* dl = m_pDynLights;
	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < time || (dl->radius == 0.0f))
			continue;

		dl->radius -= frametime * dl->decay;

		if (dl->radius < 0)
			dl->radius = 0;
	}
}

/*
====================
MsgSkyMarker_Sky

====================
*/
int CBSPRenderer::MsgSkyMarker_Sky(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	m_vSkyOrigin.x = READ_COORD();
	m_vSkyOrigin.y = READ_COORD();
	m_vSkyOrigin.z = READ_COORD();

	gHUD.m_pSkyFogSettings.affectsky = true;
	gHUD.m_pSkyFogSettings.end = READ_SHORT();
	gHUD.m_pSkyFogSettings.start = READ_SHORT();
	gHUD.m_pSkyFogSettings.color.x = (float)READ_BYTE() / 255;
	gHUD.m_pSkyFogSettings.color.y = (float)READ_BYTE() / 255;
	gHUD.m_pSkyFogSettings.color.z = (float)READ_BYTE() / 255;
	gHUD.m_pSkyFogSettings.affectsky = (READ_SHORT() == 1) ? false : true;

	if (gHUD.m_pSkyFogSettings.end < 1 && gHUD.m_pSkyFogSettings.start < 1)
		gHUD.m_pSkyFogSettings.active = false;
	else
		gHUD.m_pSkyFogSettings.active = true;

	return 1;
}

/*
====================
MsgSkyMarker_World

====================
*/
int CBSPRenderer::MsgSkyMarker_World(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	m_vSkyWorldOrigin.x = READ_COORD();
	m_vSkyWorldOrigin.y = READ_COORD();
	m_vSkyWorldOrigin.z = READ_COORD();
	m_fSkySpeed = READ_COORD();
	return 1;
}

/*
====================
MsgDynLight

====================
*/
int CBSPRenderer::MsgDynLight(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);

	cl_dlight_t* dl = CL_AllocDLight(0);

	dl->origin.x = READ_COORD();
	dl->origin.y = READ_COORD();
	dl->origin.z = READ_COORD();
	dl->radius = READ_BYTE() * 10;
	dl->color.x = (float)READ_BYTE() / 255;
	dl->color.y = (float)READ_BYTE() / 255;
	dl->color.z = (float)READ_BYTE() / 255;
	dl->die = READ_BYTE() + gEngfuncs.GetClientTime();
	dl->decay = READ_BYTE() * 10;
	return 1;
}

/*
====================
DrawShadowPasses

====================
*/
void CBSPRenderer::DrawShadowPasses()
{
	if (!m_bShaderSupport || m_pCvarWorldShaders->value <= 0)
		return;

	if (m_pCvarDynamic->value < 1)
		return;

	if (!m_bShadowSupport || m_pCvarShadows->value < 1)
		return;

	float time = gEngfuncs.GetClientTime();
	cl_dlight_t* dl = m_pDynLights;

	R_SaveGLStates();
	RenderFog();

	for (int i = 0; i < MAX_DYNLIGHTS; i++, dl++)
	{
		if (dl->die < time || (dl->radius == 0.0f) || (dl->cone_size == 0.0f) || (dl->noshadow != 0))
			continue;

		m_pCurrentDynLight = dl;
		CreateShadowMap();
	}

	// Point lights use a cube depth map instead of a projected one
	CreatePointShadowMaps();

	R_RestoreGLStates();
}

/*
====================
CreatePointShadowMaps

====================
*/
void CBSPRenderer::CreatePointShadowMaps()
{
	if (!m_bCubeShadowSupport)
		return;

	int iMaxLights = (int)m_pCvarPointShadows->value;

	if (iMaxLights < 1)
		return;

	if (iMaxLights > MAX_POINTSHADOW_MAPS)
		iMaxLights = MAX_POINTSHADOW_MAPS;

	struct pointshadow_t
	{
		cl_dlight_t* pLight;
		float flDistance;
	};

	pointshadow_t pClosest[MAX_POINTSHADOW_MAPS];
	int iNumClosest = 0;

	float flTime = gEngfuncs.GetClientTime();

	for (int i = 0; i < MAX_DYNLIGHTS; i++)
	{
		cl_dlight_t* pLight = &m_pDynLights[i];

		if (pLight->die < flTime || (pLight->radius == 0.0f) || (pLight->cone_size != 0.0f) || (pLight->noshadow != 0))
			continue;

		float flDistance = (pLight->origin - m_vShadowViewOrigin).Length();

		// Keep the lights closest to the viewer, everything else isn't worth six extra renders
		int iPos = iNumClosest;
		while (iPos > 0 && pClosest[iPos - 1].flDistance > flDistance)
			iPos--;

		if (iPos >= iMaxLights)
			continue;

		int iLast = iNumClosest;

		if (iLast >= iMaxLights)
			iLast = iMaxLights - 1;

		for (int j = iLast; j > iPos; j--)
			pClosest[j] = pClosest[j - 1];

		pClosest[iPos].pLight = pLight;
		pClosest[iPos].flDistance = flDistance;

		if (iNumClosest < iMaxLights)
			iNumClosest++;
	}

	for (int i = 0; i < iNumClosest; i++)
	{
		if (!m_bCubeShadowSupport)
			break;

		m_pCurrentDynLight = pClosest[i].pLight;
		m_vCurDLightOrigin = m_pCurrentDynLight->origin;

		GLuint uiCubeMap = GetShadowCubeMap(i);

		if (uiCubeMap == 0u)
			continue;

		CreatePointShadowCube(uiCubeMap);

		m_pCurrentDynLight->depthcube = uiCubeMap;
		m_pCurrentDynLight->cubeshadow = true;
	}
}

/*
====================
GetShadowCubeMap

====================
*/
GLuint CBSPRenderer::GetShadowCubeMap(int index)
{
	if (index < 0 || index >= MAX_POINTSHADOW_MAPS)
		return 0;

	if (m_puiShadowCubeMaps[index] != 0u)
		return m_puiShadowCubeMaps[index];

	// Ignore errors from anything that happened before this point
	while (glGetError() != GL_NO_ERROR)
	{
	}

	GLuint uiTexture = current_ext_texture_id;
	current_ext_texture_id++;

	glActiveTextureARB(GL_TEXTURE0_ARB);

	int iCurrentBinding;
	glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &iCurrentBinding);

	glBindTexture(GL_TEXTURE_CUBE_MAP, uiTexture);

	for (int i = 0; i < 6; i++)
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT32, SHADOWCUBE_RESOLUTION, SHADOWCUBE_RESOLUTION, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, nullptr);

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	// The point light shader does its own depth comparison, so no shadow sampler is used
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE_ARB, GL_NONE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_DEPTH_TEXTURE_MODE_ARB, GL_LUMINANCE);

	glBindTexture(GL_TEXTURE_CUBE_MAP, iCurrentBinding);

	if (glGetError() != GL_NO_ERROR)
	{
		// No depth cube textures on this hardware
		glDeleteTextures(1, &uiTexture);
		m_bCubeShadowSupport = false;
		return 0;
	}

	m_puiShadowCubeMaps[index] = uiTexture;
	return uiTexture;
}

/*
====================
FreeShadowCubeMaps

====================
*/
void CBSPRenderer::FreeShadowCubeMaps()
{
	for (int i = 0; i < MAX_POINTSHADOW_MAPS; i++)
	{
		if (m_puiShadowCubeMaps[i] != 0u)
		{
			glDeleteTextures(1, &m_puiShadowCubeMaps[i]);
			m_puiShadowCubeMaps[i] = 0;
		}
	}
}

/*
====================
CreatePointShadowCube

====================
*/
void CBSPRenderer::CreatePointShadowCube(GLuint cubemap)
{
	static const Vector vFaceForward[6] =
	{
		Vector(1.0f, 0.0f, 0.0f),
		Vector(-1.0f, 0.0f, 0.0f),
		Vector(0.0f, 1.0f, 0.0f),
		Vector(0.0f, -1.0f, 0.0f),
		Vector(0.0f, 0.0f, 1.0f),
		Vector(0.0f, 0.0f, -1.0f)
	};

	// Up vector that makes the rendered face match the cube map face layout
	static const Vector vFaceUp[6] =
	{
		Vector(0.0f, -1.0f, 0.0f),
		Vector(0.0f, -1.0f, 0.0f),
		Vector(0.0f, 0.0f, 1.0f),
		Vector(0.0f, 0.0f, -1.0f),
		Vector(0.0f, -1.0f, 0.0f),
		Vector(0.0f, -1.0f, 0.0f)
	};

	// Angles used by the software frustum culling of each face
	static const Vector vFaceAngles[6] =
	{
		Vector(0.0f, 0.0f, 0.0f),
		Vector(0.0f, 180.0f, 0.0f),
		Vector(0.0f, 90.0f, 0.0f),
		Vector(0.0f, 270.0f, 0.0f),
		Vector(-90.0f, 0.0f, 0.0f),
		Vector(90.0f, 0.0f, 0.0f)
	};

	float flProj[16];
	float flModel[16];

	// Doing this otherwise fucks shit up
	glGetFloatv(GL_PROJECTION_MATRIX, flProj);
	glGetFloatv(GL_MODELVIEW_MATRIX, flModel);

	// Make sure the surfaces around the light are marked visible, the cube map would be
	// empty otherwise when the light is outside of the viewer's PVS
	mleaf_t* pLeaf = Mod_PointInLeaf(m_pCurrentDynLight->origin, m_pWorld);
	R_MarkLeaves(pLeaf);

	// Ahh I love polygonoffset
	glPolygonOffset(5, 0);
	glEnable(GL_POLYGON_OFFSET_FILL);

	glColorMask(GL_ZERO, GL_ZERO, GL_ZERO, GL_ZERO);

	glCullFace(GL_FRONT);
	glDisable(GL_BLEND);
	glDisable(GL_FOG);
	glShadeModel(GL_FLAT);

	glViewport(GL_ZERO, GL_ZERO, SHADOWCUBE_RESOLUTION, SHADOWCUBE_RESOLUTION);

	// Every face is rendered into the same corner of the frame buffer, keep clears cheap
	glEnable(GL_SCISSOR_TEST);
	glScissor(GL_ZERO, GL_ZERO, SHADOWCUBE_RESOLUTION, SHADOWCUBE_RESOLUTION);

	// Disable texturing
	SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);
	glActiveTextureARB(GL_TEXTURE0_ARB);

	// 90 degree faces with an infinite far plane, same as the spot light shadow maps
	float flFrustum[] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, -1, 0, 0, -2, 0};

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMultMatrixf(flFrustum);

	glMatrixMode(GL_MODELVIEW);

	glActiveTextureARB(GL_TEXTURE0_ARB);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);

	bool bFailed = false;

	for (int i = 0; i < 6; i++)
	{
		const Vector& vForward = vFaceForward[i];
		Vector vTarget = m_pCurrentDynLight->origin + vForward;

		glLoadIdentity();
		MyLookAt(m_pCurrentDynLight->origin[0], m_pCurrentDynLight->origin[1], m_pCurrentDynLight->origin[2],
			vTarget[0], vTarget[1], vTarget[2],
			vFaceUp[i][0], vFaceUp[i][1], vFaceUp[i][2]);

		// Color writes are masked out, so only the depth buffer needs a clear
		glClear(GL_DEPTH_BUFFER_BIT);

		DrawWorldSolidInternal(vFaceAngles[i], 90.0f, m_pCurrentDynLight->radius);
		DrawShadowEntities();

		// Isolate the copy from any error the scene drawing may have left behind
		while (glGetError() != GL_NO_ERROR)
		{
		}

		// Save Depth Buffer
		glCopyTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT32, 0, 0, SHADOWCUBE_RESOLUTION, SHADOWCUBE_RESOLUTION, 0);

		// Some drivers can't copy the depth buffer into a cube map face
		GLenum uiError = glGetError();

		if (uiError != GL_NO_ERROR)
		{
			gEngfuncs.Con_Printf("Point light shadow map face %i copy failed with GL error 0x%X\n", i, (unsigned int)uiError);
			bFailed = true;
			break;
		}
	}

	glDisable(GL_SCISSOR_TEST);

	glViewport(GL_ZERO, GL_ZERO, ScreenWidth, ScreenHeight);
	glColorMask(GL_ONE, GL_ONE, GL_ONE, GL_ONE);

	glDisable(GL_POLYGON_OFFSET_FILL);

	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(flProj);

	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(flModel);

	if (bFailed)
	{
		gEngfuncs.Con_Printf("ERROR! Failed to render point light shadow maps on this hardware! Point light shadows will remain disabled.\n");

		m_bCubeShadowSupport = false;
		FreeShadowCubeMaps();
	}
}

/*
====================
DrawShadowScene

====================
*/
void CBSPRenderer::DrawShadowScene()
{
	DrawWorldSolid();
	DrawShadowEntities();
}

/*
====================
DrawShadowEntities

====================
*/
void CBSPRenderer::DrawShadowEntities()
{
	for (int i = 0; i < m_iNumRenderEntities; i++)
	{
		if (m_pRenderEntities[i]->model->type != mod_studio)
			continue;

		if (m_pRenderEntities[i]->player == 0)
		{
			g_StudioRenderer.m_pCurrentEntity = gBSPRenderer.m_pRenderEntities[i];
			g_StudioRenderer.StudioDrawModelSolid();
		}
	}

	gPropManager.RenderPropsSolid();
}

/*
====================
CreateShadowMap

====================
*/
void CBSPRenderer::CreateShadowMap()
{
	float flProj[16];
	float flModel[16];

	// Doing this otherwise fucks shit up
	glGetFloatv(GL_PROJECTION_MATRIX, flProj);
	glGetFloatv(GL_MODELVIEW_MATRIX, flModel);

	// Ahh I love polygonoffset
	glPolygonOffset(5, 0);
	glEnable(GL_POLYGON_OFFSET_FILL);

	// Completely clear everything
	glClearColor(GL_ZERO, GL_ZERO, GL_ZERO, GL_ZERO);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_ACCUM_BUFFER_BIT);
	glColorMask(GL_ZERO, GL_ZERO, GL_ZERO, GL_ZERO);

	glCullFace(GL_FRONT);
	glDisable(GL_BLEND);
	glDisable(GL_FOG);
	glShadeModel(GL_FLAT);

	glViewport(GL_ZERO, GL_ZERO, DEPTHMAP_RESOLUTION, DEPTHMAP_RESOLUTION);

	// Disable texturing
	SetTexEnvs(ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF, ENVSTATE_OFF);
	glActiveTextureARB(GL_TEXTURE0_ARB);

	float flSize = tan((M_PI / 360) * m_pCurrentDynLight->cone_size);
	float flFrustum[] = {2 / (flSize * 2), 0, 0, 0, 0, 2 / (flSize * 2), 0, 0, 0, 0, -1, -1, 0, 0, -2, 0};

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMultMatrixf(flFrustum);

	// Asscawks
	Vector vAngles = m_pCurrentDynLight->angles;
	FixVectorForSpotlight(vAngles);
	AngleVectors(vAngles, m_vCurSpotForward, nullptr, nullptr);

	int bReversed = IsPitchReversed(m_pCurrentDynLight->angles[PITCH]);
	Vector vTarget = m_pCurrentDynLight->origin + (m_vCurSpotForward * m_pCurrentDynLight->radius);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	MyLookAt(m_pCurrentDynLight->origin[0], m_pCurrentDynLight->origin[1], m_pCurrentDynLight->origin[2], vTarget[0], vTarget[1], vTarget[2], 0, 0, (bReversed != 0) ? -1 : 1);

	DrawShadowScene();

	// Save Depth Buffer
	glBindTexture(GL_TEXTURE_2D, m_pCurrentDynLight->depth);
	glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, 0, 0, DEPTHMAP_RESOLUTION, DEPTHMAP_RESOLUTION, 0);

	glViewport(GL_ZERO, GL_ZERO, ScreenWidth, ScreenHeight);
	glColorMask(GL_ONE, GL_ONE, GL_ONE, GL_ONE);

	glDisable(GL_POLYGON_OFFSET_FILL);

	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(flProj);

	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(flModel);
}

/*
====================
DrawWorldSolid

====================
*/
void CBSPRenderer::DrawWorldSolid()
{
	DrawWorldSolidInternal(m_pCurrentDynLight->angles, m_pCurrentDynLight->cone_size, m_pCurrentDynLight->radius);
}

/*
====================
DrawWorldSolidInternal

====================
*/
void CBSPRenderer::DrawWorldSolidInternal(Vector vAngles, float flFOV, float flFarDist)
{
	gHUD.viewFrustum.SetFrustum(vAngles, m_pCurrentDynLight->origin, flFOV, flFarDist);
	VectorCopy(vAngles, m_vViewAngles);
	VectorCopy(m_pCurrentDynLight->origin, m_vRenderOrigin);
	m_pWorld = IEngineStudio.GetModelByIndex(1);

	// Advance frame count here
	m_iFrameCount++;

	// Render everything
	if (m_pViewLeaf->contents != CONTENTS_SOLID)
		m_iVisFrame = m_pViewLeaf->visframe;
	else
		m_iVisFrame = -2;

	m_pCurrentEntity = gEngfuncs.GetEntityByIndex(0);
	m_vVecToEyes = m_vRenderOrigin;

	EnableVertexArray();
	RecursiveWorldNodeSolid(m_pWorld->nodes);
	DrawDetailsSolid();

	if (g_StudioRenderer.m_pCvarDrawEntities->value != 0.0f)
	{
		for (int i = 0; i < m_iNumRenderEntities; i++)
		{
			if (IsEntityTransparent(m_pRenderEntities[i]) == 0)
				DrawBrushModelSolid(m_pRenderEntities[i]);
		}
	}
	DisableVertexArray();
}

/*
====================
RecursiveWorldNodeSolid

====================
*/
void CBSPRenderer::RecursiveWorldNodeSolid(mnode_t* node)
{
	int c, side;
	mplane_t* plane;
	msurface_t *surf, **mark;
	mleaf_t* pleaf;
	float dot;

	if (node->contents == CONTENTS_SOLID)
		return; // solid

	if (node->visframe != m_iVisFrame && m_iVisFrame != -2)
		return;

	if (gHUD.viewFrustum.CullBox(node->minmaxs, node->minmaxs + 3))
		return;

	// if a leaf node, draw stuff
	if (node->contents < 0)
	{
		pleaf = (mleaf_t*)node;
		mark = pleaf->firstmarksurface;
		c = pleaf->nummarksurfaces;

		if (c != 0)
		{
			do
			{
				(*mark)->visframe = m_iFrameCount;
				mark++;
			} while (--c != 0);
		}
		return;
	}

	// node is just a decision point, so go down the apropriate sides
	// find which side of the node we are on
	plane = node->plane;
	switch (plane->type)
	{
	case PLANE_X:
		dot = m_vRenderOrigin[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = m_vRenderOrigin[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = m_vRenderOrigin[2] - plane->dist;
		break;
	default:
		SSEDotProductSub(&dot, &m_vRenderOrigin, &plane->normal, &plane->dist);
		break;
	}

	if (dot >= 0)
		side = 0;
	else
		side = 1;

	// recurse down the children, front side first
	RecursiveWorldNodeSolid(node->children[side]);

	// draw stuff
	c = node->numsurfaces;
	if (c != 0)
	{
		surf = m_pWorld->surfaces + node->firstsurface;

		if (dot < 0 - BACKFACE_EPSILON)
			side = SURF_PLANEBACK;
		else if (dot > BACKFACE_EPSILON)
			side = 0;

		for (int i = 0; i < node->numsurfaces; i++, surf++)
		{
			if (surf->visframe != m_iFrameCount)
				continue;

			// don't backface underwater surfaces, because they warp
			if (((surf->flags & SURF_UNDERWATER) == 0) && (((dot < 0) ^ !((surf->flags & SURF_PLANEBACK) == 0)) != 0))
				continue; // wrong side

			if ((surf->flags & SURF_DRAWSKY) != 0)
				continue;

			if ((surf->flags & SURF_DRAWTURB) != 0)
				continue;

			DrawPolyFromArray(m_pWorld->surfaces, surf);
		}
	}

	// recurse down the back side
	RecursiveWorldNodeSolid(node->children[side == 0]);
};


/*
====================
DrawDetailsSolid

====================
*/
void CBSPRenderer::DrawDetailsSolid()
{
	if (m_iNumDetailObjects == 0)
		return;

	detailobject_t* pCurObject = m_pDetailObjects;
	for (int i = 0; i < m_iNumDetailObjects; i++, pCurObject++)
	{
		int j = 0;
		for (j = 0; j < pCurObject->numleafs; j++)
			if ((m_pPVS[pCurObject->leafnums[j] >> 3] & (1 << (pCurObject->leafnums[j] & 7))) != 0)
				break;

		if (j == pCurObject->numleafs)
			continue;

		if (gHUD.viewFrustum.CullBox(pCurObject->mins, pCurObject->maxs))
			continue;

		if (pCurObject->rendermode == kRenderTransAlpha)
		{
			glEnable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0.5);

			SetTexEnvs(ENVSTATE_REPLACE);
			SetTexPointer(0, TC_TEXTURE);
		}

		pCurObject->visframe = m_iFrameCount; // For dynlights
		msurface_t* psurf = m_pDetailObjectSurfaces + pCurObject->firstsurface;
		for (int j = 0; j < pCurObject->numsurfaces; j++, psurf++)
		{
			float dot;
			mplane_t* pplane = psurf->plane;
			SSEDotProductSub(&dot, &m_vVecToEyes, &pplane->normal, &pplane->dist);

			if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) ||
				(((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
			{
				if (pCurObject->rendermode == kRenderTransAlpha)
					Bind2DTexture(GL_TEXTURE0_ARB, psurf->texinfo->texture->gl_texturenum);

				DrawPolyFromArray(m_pDetailObjectSurfaces, psurf);
				psurf->visframe = m_iFrameCount;
			}
		}

		if (pCurObject->rendermode == kRenderTransAlpha)
		{
			glDisable(GL_ALPHA_TEST);
			glAlphaFunc(GL_GREATER, 0);

			SetTexEnvs(ENVSTATE_OFF);
			SetTexPointer(0, TC_OFF);
		}
	}
}

/*
====================
DrawBrushModelSolid

====================
*/
void CBSPRenderer::DrawBrushModelSolid(cl_entity_t* pEntity)
{
	Vector mins, maxs;
	int i;
	msurface_t* psurf;
	float dot;
	mplane_t* pplane;
	bool bRotated = false;

	m_pCurrentEntity = pEntity;
	model_t* pModel = m_pCurrentEntity->model;

	if (m_pCurrentEntity->model == m_pWorld || m_pCurrentEntity->model->type != mod_brush || m_pCurrentEntity->curstate.renderfx == 70)
		return;

	if (m_pCurrentEntity->curstate.rendermode != NULL && m_pCurrentEntity->curstate.renderamt == NULL)
		return;

	if ((m_pCurrentEntity->angles[0] != 0.0f) || (m_pCurrentEntity->angles[1] != 0.0f) || (m_pCurrentEntity->angles[2] != 0.0f))
	{
		bRotated = true;
		for (i = 0; i < 3; i++)
		{
			mins[i] = m_pCurrentEntity->origin[i] - pModel->radius;
			maxs[i] = m_pCurrentEntity->origin[i] + pModel->radius;
		}
	}
	else
	{
		mins = m_pCurrentEntity->origin + pModel->mins;
		maxs = m_pCurrentEntity->origin + pModel->maxs;
	}

	if (gHUD.viewFrustum.CullBox(mins, maxs))
		return;

	m_vVecToEyes = m_vRenderOrigin - m_pCurrentEntity->origin;

	if (bRotated)
	{
		Vector temp;
		Vector forward, right, up;

		temp = m_vVecToEyes;
		AngleVectors(m_pCurrentEntity->angles, forward, right, up);
		DotProductSSE(&m_vVecToEyes[0], temp, forward);
		DotProductSSE(&m_vVecToEyes[1], temp, right);
		DotProductSSE(&m_vVecToEyes[2], temp, up);
		m_vVecToEyes[1] = -m_vVecToEyes[1];
	}

	m_pCurrentEntity->visframe = m_iFrameCount;

	glPushMatrix();
	m_pCurrentEntity->angles[0] = -m_pCurrentEntity->angles[0];
	R_RotateForEntity(m_pCurrentEntity);
	m_pCurrentEntity->angles[0] = -m_pCurrentEntity->angles[0];

	if (m_pCurrentEntity->curstate.rendermode == kRenderTransAlpha)
	{
		glEnable(GL_ALPHA_TEST);
		glAlphaFunc(GL_GREATER, 0.25);

		SetTexEnvs(ENVSTATE_REPLACE);
		SetTexPointer(0, TC_TEXTURE);
	}

	psurf = &m_pWorld->surfaces[pModel->firstmodelsurface];
	for (i = 0; i < pModel->nummodelsurfaces; i++, psurf++)
	{
		pplane = psurf->plane;
		SSEDotProductSub(&dot, &m_vVecToEyes, &pplane->normal, &pplane->dist);
		if ((((psurf->flags & SURF_PLANEBACK) != 0) && (dot < -BACKFACE_EPSILON)) || (((psurf->flags & SURF_PLANEBACK) == 0) && (dot > BACKFACE_EPSILON)))
		{
			psurf->visframe = m_iFrameCount;

			if ((psurf->flags & SURF_DRAWSKY) != 0)
				continue;

			if ((psurf->flags & SURF_DRAWTURB) != 0)
				continue;

			Bind2DTexture(GL_TEXTURE0_ARB, psurf->texinfo->texture->gl_texturenum);
			DrawPolyFromArray(m_pWorld->surfaces, psurf);
		}
	}

	if (m_pCurrentEntity->curstate.rendermode == kRenderTransAlpha)
	{
		SetTexEnvs(ENVSTATE_OFF);
		SetTexPointer(0, TC_OFF);
		glDisable(GL_ALPHA_TEST);
	}

	glPopMatrix();
}
