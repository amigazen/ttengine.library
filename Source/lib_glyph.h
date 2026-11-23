/* Single-glyph metrics / mono map / kerning (V7.4). */

#ifndef TTE_LIB_GLYPH_H
#define TTE_LIB_GLYPH_H

#include "lib.h"

#ifdef __amigaos4__

BOOL VARARGS68K _TTEngine_TT_GetGlyphMetricsA(struct TTEngineIFace *,
	APTR font, ULONG code, struct TT_GlyphMetrics *out, struct TagItem *taglist);
LONG VARARGS68K _TTEngine_TT_GetKerning(struct TTEngineIFace *,
	APTR font, ULONG code1, ULONG code2);
struct TT_GlyphMap * VARARGS68K _TTEngine_TT_GetGlyphMapA(struct TTEngineIFace *,
	APTR font, ULONG code, struct TagItem *taglist);
VOID VARARGS68K _TTEngine_TT_FreeGlyphMap(struct TTEngineIFace *,
	struct TT_GlyphMap *map);

#elif __MORPHOS__

BOOL tt_GetGlyphMetricsA(void);
LONG tt_GetKerning(void);
struct TT_GlyphMap *tt_GetGlyphMapA(void);
void tt_FreeGlyphMap(void);

#else

__ASM__ __SAVE_DS__ BOOL tt_GetGlyphMetricsA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code),
	__REG__(a1, struct TT_GlyphMetrics *out),
	__REG__(a2, struct TagItem *taglist));
__ASM__ __SAVE_DS__ LONG tt_GetKerning(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code1),
	__REG__(d1, ULONG code2));
__ASM__ __SAVE_DS__ struct TT_GlyphMap *tt_GetGlyphMapA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code),
	__REG__(a1, struct TagItem *taglist));
__ASM__ __SAVE_DS__ void tt_FreeGlyphMap(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, struct TT_GlyphMap *map));

#endif

#endif
