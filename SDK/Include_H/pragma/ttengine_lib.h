#ifndef PRAGMA_TTENGINE_LIB_H
#define PRAGMA_TTENGINE_LIB_H

/*
** Aztec 'C', Maxon 'C' and StormC format pragma files
*/

#ifndef CLIB_TTENGINE_PROTOS_H
#include <clib/ttengine_protos.h>
#endif /* CLIB_TTENGINE_PROTOS_H */

/*--- functions in V4 or higher --- */
#pragma amicall(TTEngineBase, 0x1E, TT_OpenFontA(a0))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x1E, TT_OpenFont(a0))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x24, TT_SetFont(a1,a0))
#pragma amicall(TTEngineBase, 0x2A, TT_CloseFont(a0))
#pragma amicall(TTEngineBase, 0x30, TT_Text(a1,a0,d0))
#pragma amicall(TTEngineBase, 0x36, TT_SetAttrsA(a1,a0))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x36, TT_SetAttrs(a1,a0))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x3C, TT_GetAttrsA(a1,a0))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x3C, TT_GetAttrs(a1,a0))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x42, TT_TextLength(a1,a0,d0))
#pragma amicall(TTEngineBase, 0x48, TT_TextExtent(a1,a0,d0,a2))
#pragma amicall(TTEngineBase, 0x4E, TT_TextFit(a1,a0,d0,a2,a3,d1,d2,d3))
/*--- functions in V5 or higher --- */
#pragma amicall(TTEngineBase, 0x54, TT_GetPixmapA(a1,a2,d0,a0))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x54, TT_GetPixmap(a1,a2,d0,a0))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x5A, TT_FreePixmap(a0))
#pragma amicall(TTEngineBase, 0x60, TT_ReleaseRastPort(a1))
#define TT_DoneRastPort TT_ReleaseRastPort
/*--- functions in V6 or higher --- */
#pragma amicall(TTEngineBase, 0x66, TT_AllocRequest())
#pragma amicall(TTEngineBase, 0x6C, TT_RequestA(a0,a1))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x6C, TT_Request(a0,a1))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x72, TT_FreeRequest(a0))
/*--- functions in V7 or higher --- */
#pragma amicall(TTEngineBase, 0x78, TT_ObtainFamilyListA(a0))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x78, TT_ObtainFamilyList(a0))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x7E, TT_FreeFamilyList(a0))
#pragma amicall(TTEngineBase, 0x84, TT_CharPositions(a1,a0,d0,a2))
/*--- amigazen glyph APIs --- */
#pragma amicall(TTEngineBase, 0x8A, TT_GetGlyphMetricsA(a0,d0,a1,a2))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x8A, TT_GetGlyphMetrics(a0,d0,a1,a2))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x90, TT_GetKerning(a0,d0,d1))
#pragma amicall(TTEngineBase, 0x96, TT_GetGlyphMapA(a0,d0,a1))
#if defined(__STORM__)
#pragma tagcall(TTEngineBase, 0x96, TT_GetGlyphMap(a0,d0,a1))
#endif /* __STORM__ */
#pragma amicall(TTEngineBase, 0x9C, TT_FreeGlyphMap(a0))

#endif /* PRAGMA_TTENGINE_LIB_H */
