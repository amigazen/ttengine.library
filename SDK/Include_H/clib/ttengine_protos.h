#ifndef CLIB_TTENGINE_PROTOS_H
#define CLIB_TTENGINE_PROTOS_H

/*
** 'C' prototypes. For use with 32 bit integers only.
**
** LVO order matches MorphOS through TT_CharPositions; amigazen glyph
** APIs follow.
*/

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef UTILITY_TAGITEM_H
#include <utility/tagitem.h>
#endif
#ifndef LIBRARIES_TTENGINE_H
#include <libraries/ttengine.h>
#endif
#ifndef GRAPHICS_TEXT_H
#include <graphics/text.h>
#endif
#ifndef GRAPHICS_RASTPORT_H
#include <graphics/rastport.h>
#endif

/*--- functions in V4 or higher ---*/
APTR TT_OpenFontA(struct TagItem *taglist);
APTR TT_OpenFont(Tag firstTag, ...);
BOOL TT_SetFont(struct RastPort *rp, APTR font);
void TT_CloseFont(APTR font);
void TT_Text(struct RastPort *rp, APTR string, ULONG count);
ULONG TT_SetAttrsA(struct RastPort *rp, struct TagItem *taglist);
ULONG TT_SetAttrs(struct RastPort *rp, ...);
ULONG TT_GetAttrsA(struct RastPort *rp, struct TagItem *taglist);
ULONG TT_GetAttrs(struct RastPort *rp, ...);
ULONG TT_TextLength(struct RastPort *rp, APTR string, ULONG count);
void TT_TextExtent(struct RastPort *rp, APTR string, LONG count, struct TextExtent *te);
ULONG TT_TextFit(struct RastPort *rp, APTR string, ULONG count, struct TextExtent *te, struct TextExtent *tec, LONG dir, ULONG cwidth, ULONG cheight);
/*--- functions in V5 or higher ---*/
struct TT_Pixmap *TT_GetPixmapA(APTR font, APTR string, ULONG count, struct TagItem *taglist);
struct TT_Pixmap *TT_GetPixmap(APTR font, APTR string, ULONG count, ...);
void TT_FreePixmap(struct TT_Pixmap *pixmap);
void TT_ReleaseRastPort(struct RastPort *rp);
#define TT_DoneRastPort TT_ReleaseRastPort
/*--- functions in V6 or higher ---*/
APTR TT_AllocRequest(void);
struct TagItem *TT_RequestA(APTR request, struct TagItem *taglist);
struct TagItem *TT_Request(APTR request, ...);
void TT_FreeRequest(APTR request);
/*--- functions in V7 or higher ---*/
STRPTR *TT_ObtainFamilyListA(struct TagItem *taglist);
STRPTR *TT_ObtainFamilyList(Tag firstTag, ...);
void TT_FreeFamilyList(STRPTR *list);
/* MorphOS entry point (LVO -132); also present on amigazen builds. */
ULONG TT_CharPositions(struct RastPort *rp, APTR string, ULONG count, FLOAT *positions);
/*--- amigazen glyph APIs (after MorphOS CharPositions slot) ---*/
BOOL TT_GetGlyphMetricsA(APTR font, ULONG code, struct TT_GlyphMetrics *out, struct TagItem *taglist);
BOOL TT_GetGlyphMetrics(APTR font, ULONG code, struct TT_GlyphMetrics *out, ...);
LONG TT_GetKerning(APTR font, ULONG code1, ULONG code2);
struct TT_GlyphMap *TT_GetGlyphMapA(APTR font, ULONG code, struct TagItem *taglist);
struct TT_GlyphMap *TT_GetGlyphMap(APTR font, ULONG code, ...);
void TT_FreeGlyphMap(struct TT_GlyphMap *map);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CLIB_TTENGINE_PROTOS_H */
