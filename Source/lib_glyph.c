/* Single-glyph metrics, mono GlyphMap, and pair kerning for layout callers. */

#define __NOLIBBASE__

#include <proto/exec.h>
#include <proto/utility.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include "lib.h"
#include "lib_glyph.h"

extern struct CachedBitmap *get_glyph_bitmap(struct TTEngineBase *ttb,
	struct RenderEnv *re, ULONG index);

static void setup_local_env(struct TTEngineBase *ttb, struct RenderEnv *lre,
	APTR font, struct TagItem *taglist, BOOL force_mono)
{
	USELIB(UtilityBase, IUtility, UtilityIFace);
	BOOL use_mono;

	lre->re_Flags = 0;
	lre->re_TargetRPort = NULL;
	lre->re_TargetCMap = NULL;
	lre->re_LoadedFont = (struct LoadedFont *)font;
	lre->re_Antialias = GetTagData(TT_Antialias, TT_Antialias_Auto, taglist);
	lre->re_Encoding = GetTagData(TT_Encoding, TT_Encoding_Default, taglist);
	lre->re_CustomEncTable = NULL;
	lre->re_Transparency = 0;
	lre->re_SoftStyle = GetTagData(TT_SoftStyle, TT_SoftStyle_None, taglist);
	lre->re_Matrix.xx = 0x00010000;
	lre->re_Matrix.xy = 0;
	lre->re_Matrix.yx = 0;
	lre->re_Matrix.yy = 0x00010000;
	lre->re_ForceFixed = GetTagData(TT_ForceFixedWidth, 0, taglist);
	lre->re_Pixmap = NULL;
	lre->re_PixmapSize = 0;
	lre->re_RenderBuffer = NULL;
	lre->re_RendBufSize = 0;
	lre->re_GammaCf = ttb->ttb_DefGamma;

	use_mono = force_mono;
	if (!use_mono && lre->re_Antialias == TT_Antialias_Off)
		use_mono = TRUE;
	if (!use_mono && lre->re_Antialias == TT_Antialias_Auto) {
		UWORD smin, smax, fsize;

		smin = ((struct LoadedFont *)font)->lf_NoAntialiasMin;
		smax = ((struct LoadedFont *)font)->lf_NoAntialiasMax;
		fsize = ((struct LoadedFont *)font)->lf_CachedSize->cs_PixelSize;
		if (fsize >= smin && fsize <= smax)
			use_mono = TRUE;
	}

	if (use_mono) {
		lre->re_RenderMode = ft_render_mode_mono;
		lre->re_BitmapMode = ft_pixel_mode_mono;
	} else {
		lre->re_RenderMode = 0;
		lre->re_BitmapMode = ft_pixel_mode_grays;
	}
}

//==========================================================================================================================================================
// TT_GetGlyphMetricsA
//==========================================================================================================================================================

#ifdef __amigaos4__

BOOL VARARGS68K _TTEngine_TT_GetGlyphMetricsA(struct TTEngineIFace *Self,
	APTR font, ULONG code, struct TT_GlyphMetrics *out, struct TagItem *taglist)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)Self->Data.LibBase;

#elif __MORPHOS__

BOOL tt_GetGlyphMetricsA(void)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)REG_A6;
	APTR font = (APTR)REG_A0;
	ULONG code = REG_D0;
	struct TT_GlyphMetrics *out = (struct TT_GlyphMetrics *)REG_A1;
	struct TagItem *taglist = (struct TagItem *)REG_A2;

#else

__ASM__ __SAVE_DS__ BOOL tt_GetGlyphMetricsA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code),
	__REG__(a1, struct TT_GlyphMetrics *out),
	__REG__(a2, struct TagItem *taglist))
{

#endif
	struct RenderEnv lre;
	struct CachedBitmap *cb;
	ULONG index;
	FT_Face face;

	if (font == NULL || out == NULL)
		return FALSE;

	setup_local_env(ttb, &lre, font, taglist, FALSE);
	face = lre.re_LoadedFont->lf_Face;
	index = FT_Get_Char_Index(face, code);
	cb = get_glyph_bitmap(ttb, &lre, index);
	if (cb == NULL)
		return FALSE;

	out->tgm_Size = sizeof(struct TT_GlyphMetrics);
	out->tgm_AdvanceX = cb->cb_AdvanceX >> 6;
	out->tgm_AdvanceY = cb->cb_AdvanceY >> 6;
	out->tgm_OffsetX = cb->cb_OffsetX;
	out->tgm_OffsetY = cb->cb_OffsetY;
	out->tgm_LeftBearing = cb->cb_LeftBearing >> 6;
	out->tgm_RightBearing = cb->cb_RightBearing >> 6;
	out->tgm_TopBearing = cb->cb_TopBearing >> 6;
	out->tgm_BottomBearing = cb->cb_BottomBearing >> 6;
	return TRUE;
}

//==========================================================================================================================================================
// TT_GetKerning
//==========================================================================================================================================================

#ifdef __amigaos4__

LONG VARARGS68K _TTEngine_TT_GetKerning(struct TTEngineIFace *Self,
	APTR font, ULONG code1, ULONG code2)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)Self->Data.LibBase;

#elif __MORPHOS__

LONG tt_GetKerning(void)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)REG_A6;
	APTR font = (APTR)REG_A0;
	ULONG code1 = REG_D0;
	ULONG code2 = REG_D1;

#else

__ASM__ __SAVE_DS__ LONG tt_GetKerning(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code1),
	__REG__(d1, ULONG code2))
{

#endif
	FT_Face face;
	ULONG g1, g2;
	FT_Vector delta;

	(void)ttb;
	if (font == NULL)
		return 0;
	face = ((struct LoadedFont *)font)->lf_Face;
	if (!FT_HAS_KERNING(face))
		return 0;
	g1 = FT_Get_Char_Index(face, code1);
	g2 = FT_Get_Char_Index(face, code2);
	if (g1 == 0 || g2 == 0)
		return 0;
	delta.x = 0;
	delta.y = 0;
	FT_Get_Kerning(face, g1, g2, ft_kerning_unfitted, &delta);
	return (LONG)(delta.x >> 6);
}

//==========================================================================================================================================================
// TT_GetGlyphMapA / TT_FreeGlyphMap — 1-bit map for bullet-style consumers
//==========================================================================================================================================================

#ifdef __amigaos4__

struct TT_GlyphMap * VARARGS68K _TTEngine_TT_GetGlyphMapA(struct TTEngineIFace *Self,
	APTR font, ULONG code, struct TagItem *taglist)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)Self->Data.LibBase;

#elif __MORPHOS__

struct TT_GlyphMap *tt_GetGlyphMapA(void)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)REG_A6;
	APTR font = (APTR)REG_A0;
	ULONG code = REG_D0;
	struct TagItem *taglist = (struct TagItem *)REG_A1;

#else

__ASM__ __SAVE_DS__ struct TT_GlyphMap *tt_GetGlyphMapA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font),
	__REG__(d0, ULONG code),
	__REG__(a1, struct TagItem *taglist))
{

#endif
	USESYSBASE;
	struct RenderEnv lre;
	struct CachedBitmap *cb;
	struct TT_GlyphMap *gm;
	ULONG index;
	ULONG bmsize;
	FT_Face face;

	if (font == NULL)
		return NULL;

	setup_local_env(ttb, &lre, font, taglist, TRUE);
	face = lre.re_LoadedFont->lf_Face;
	index = FT_Get_Char_Index(face, code);
	cb = get_glyph_bitmap(ttb, &lre, index);
	if (cb == NULL || cb->cb_Bitmap.buffer == NULL)
		return NULL;

	gm = (struct TT_GlyphMap *)AllocPooled(ttb->ttb_MemPool, sizeof(*gm));
	if (gm == NULL)
		return NULL;

	gm->tgg_Size = sizeof(*gm);
	gm->tgg_Width = (UWORD)cb->cb_Bitmap.width;
	gm->tgg_Height = (UWORD)cb->cb_Bitmap.rows;
	gm->tgg_Modulo = (UWORD)cb->cb_Bitmap.pitch;
	gm->tgg_OffsetX = cb->cb_OffsetX;
	gm->tgg_OffsetY = cb->cb_OffsetY;
	gm->tgg_AdvanceX = cb->cb_AdvanceX >> 6;
	bmsize = (ULONG)cb->cb_Bitmap.rows * (ULONG)cb->cb_Bitmap.pitch;
	gm->tgg_BitMap = AllocPooled(ttb->ttb_MemPool, bmsize ? bmsize : 1);
	if (gm->tgg_BitMap == NULL) {
		FreePooled(ttb->ttb_MemPool, gm, sizeof(*gm));
		return NULL;
	}
	if (bmsize)
		CopyMem(cb->cb_Bitmap.buffer, gm->tgg_BitMap, bmsize);
	return gm;
}

#ifdef __amigaos4__

VOID VARARGS68K _TTEngine_TT_FreeGlyphMap(struct TTEngineIFace *Self,
	struct TT_GlyphMap *map)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)Self->Data.LibBase;

#elif __MORPHOS__

void tt_FreeGlyphMap(void)
{
	struct TTEngineBase *ttb = (struct TTEngineBase *)REG_A6;
	struct TT_GlyphMap *map = (struct TT_GlyphMap *)REG_A0;

#else

__ASM__ __SAVE_DS__ void tt_FreeGlyphMap(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, struct TT_GlyphMap *map))
{

#endif
	USESYSBASE;
	ULONG bmsize;

	if (map == NULL)
		return;
	bmsize = (ULONG)map->tgg_Height * (ULONG)map->tgg_Modulo;
	if (map->tgg_BitMap != NULL)
		FreePooled(ttb->ttb_MemPool, map->tgg_BitMap, bmsize ? bmsize : 1);
	FreePooled(ttb->ttb_MemPool, map, sizeof(*map));
}
