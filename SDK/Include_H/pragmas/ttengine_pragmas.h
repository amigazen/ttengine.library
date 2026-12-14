#ifndef PRAGMAS_TTENGINE_PRAGMAS_H
#define PRAGMAS_TTENGINE_PRAGMAS_H

/*
** Lattice 'C', Aztec 'C', SAS/C and DICE format pragma files.
**
** LVO offsets match MorphOS through TT_CharPositions (-132 / 0x84).
*/

#ifndef CLIB_TTENGINE_PROTOS_H
#include <clib/ttengine_protos.h>
#endif /* CLIB_TTENGINE_PROTOS_H */

/*--- functions in V4 or higher --- */
#pragma libcall TTEngineBase TT_OpenFontA 1E 801
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_OpenFont 1E 801
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_SetFont 24 8902
#pragma libcall TTEngineBase TT_CloseFont 2A 801
#pragma libcall TTEngineBase TT_Text 30 08903
#pragma libcall TTEngineBase TT_SetAttrsA 36 8902
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_SetAttrs 36 8902
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_GetAttrsA 3C 8902
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_GetAttrs 3C 8902
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_TextLength 42 08903
#pragma libcall TTEngineBase TT_TextExtent 48 A08904
#pragma libcall TTEngineBase TT_TextFit 4E 321BA08908
/*--- functions in V5 or higher --- */
#pragma libcall TTEngineBase TT_GetPixmapA 54 80A904
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_GetPixmap 54 80A904
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_FreePixmap 5A 801
#pragma libcall TTEngineBase TT_ReleaseRastPort 60 901
#define TT_DoneRastPort TT_ReleaseRastPort
/*--- functions in V6 or higher --- */
#pragma libcall TTEngineBase TT_AllocRequest 66 00
#pragma libcall TTEngineBase TT_RequestA 6C 9802
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_Request 6C 9802
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_FreeRequest 72 801
/*--- functions in V7 or higher --- */
#pragma libcall TTEngineBase TT_ObtainFamilyListA 78 801
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_ObtainFamilyList 78 801
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_FreeFamilyList 7E 801
/* MorphOS CharPositions at -132 (0x84); (a1,a0,d0,a2) → mask A08904 */
#pragma libcall TTEngineBase TT_CharPositions 84 A08904
/*--- amigazen glyph APIs --- */
/* GetGlyphMetricsA(font,code,out,taglist)=(a0,d0,a1,a2) → mask A90804 */
#pragma libcall TTEngineBase TT_GetGlyphMetricsA 8A A90804
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_GetGlyphMetrics 8A A90804
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_GetKerning 90 10803
#pragma libcall TTEngineBase TT_GetGlyphMapA 96 90803
#if defined(__SASC_60)
#pragma tagcall TTEngineBase TT_GetGlyphMap 96 90803
#endif /* __SASC_60 */
#pragma libcall TTEngineBase TT_FreeGlyphMap 9C 801

#endif /* PRAGMAS_TTENGINE_PRAGMAS_H */
