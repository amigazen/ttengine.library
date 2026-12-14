/* $VER: lib.h 7.4 (23.11.2026) */

#ifndef TTE_LIB_H
#define TTE_LIB_H

#define __NOLIBBASE__

#include <ft2build.h>
#include FT_FREETYPE_H
#include <graphics/text.h>
#include <exec/libraries.h>
#include <exec/semaphores.h>
#include <utility/tagitem.h>
#include <dos/dos.h>
#include <clib/compiler-specific.h>

#ifdef __MORPHOS__
#include <clib/debug_protos.h>
#endif

#ifdef __amigaos4__
#include <interfaces/ttengine.h>
#endif

#include "ttengine.h"

#ifndef __amigaos4__
#define USELIB(b, i, s) struct Library * b = ttb->ttb_##b
#define USELIB_G(b, i, s) struct Library * b = Ttb->ttb_##b
#define USESYSBASE struct Library *SysBase = ttb->ttb_SysBase
#define USESYSBASE_G struct Library *SysBase = Ttb->ttb_SysBase
#else
#define USELIB(b, i, s) struct s * i = ttb->ttb_##i
#define USELIB_G(b, i, s) struct s * i = Ttb->ttb_##i
#define USESYSBASE struct ExecIFace *IExec = ttb->ttb_IExec
#define USESYSBASE_G struct ExecIFace *IExec = Ttb->ttb_IExec
#endif

extern struct TTEngineBase *Ttb;

#ifndef __amigaos4__
extern struct Library *SysBase;
#endif

/* === DEBUG STUFF === */

#ifndef __FUNCTION__
#define __FUNCTION__ ""
#endif

#define LD(x)
#define kp(a) kprintf("TTEngine: [" __FILE__ "/%ld] " __FUNCTION__ "() " a "\n", __LINE__)
#define kp1(a, b) kprintf("TTEngine: [" __FILE__ "/%ld] " __FUNCTION__ "() " a "\n", __LINE__, (ULONG)b)
#define kp2(a, b, c) kprintf("TTEngine: [" __FILE__ "/%ld] " __FUNCTION__ "() " a "\n", __LINE__, (ULONG)b, (ULONG)c)

/* destination bitmap types */

#define DEST_LUT       0
#define DEST_RGB       1


/* ====== PRIVATE STRUCTURES, DO NOT TOUCH! ====== */

struct FontName
{
	STRPTR fn_Text;
	ULONG fn_Length;
};

/* LoadedFont flags */

#define LFF_SOFTITALIC     0x00000001           /* font is sheared right to generate italic style */
#define LFF_SYMBOL         0x00000002           /* MS Symbol cmap (Wingdings etc.): byte|0xF000 */


struct LoadedFont
{
	struct Node            lf_Node;
	struct SignalSemaphore lf_Lock;             /* lf_Face operations lock */
	FT_Face                lf_Face;
	struct CachedSize     *lf_CachedSize;
	LONG                   lf_Ascender;
	LONG                   lf_Descender;
	UWORD                  lf_NoAntialiasMin;
	UWORD                  lf_NoAntialiasMax;
	WORD                   lf_UnderPos;         /* underline position (scaled) */
	WORD                   lf_UnderThk;         /* underline thickness (scaled) */
	WORD                   lf_StrikePos;        /* overstrike position (scaled) */
	struct FontName        lf_Name;
	struct FontName        lf_Family;
	struct FontName        lf_FullName;
	ULONG                  lf_OpenCnt;
	ULONG                  lf_Flags;
	LONG                   lf_DesignHeight;
	LONG                   lf_MaxTop;
	LONG                   lf_MaxBottom;
	LONG                   lf_RealAscender;
	LONG                   lf_RealDescender;
	LONG                   lf_AccentedAscender;
	LONG                   lf_Width;
	FT_Matrix              lf_BaseMatrix;       /* OpenFont soft-italic shear */
	BOOL                   lf_HasBaseMatrix;
};

/* AA hot path sizes (used by TTEngineBase and blend helpers). */
#define TTE_BLEND_LEVELS  32
#define TTE_BLEND_SLOTS   4
#define TTE_BUF_POOL      4
#define TTE_BUF_DEFAULT   (64UL * 64UL * 4UL)

/* Precomputed soft-pixel blend: dst = t[channel][level][bg]. */
struct TTEBlendTable
{
	ULONG key;       /* FG as 0x00RRGGBB */
	ULONG gamma_cf;
	UBYTE t[3][TTE_BLEND_LEVELS + 1][256];
};

struct TTEBufSlot
{
	APTR  buf;
	ULONG size;
	UBYTE busy;
};

struct TTEngineBase
{
	struct Library             ttb_Lib;
	struct Library            *ttb_SysBase;
	struct Library            *ttb_DOSBase;
	struct Library            *ttb_GfxBase;
	struct Library            *ttb_CyberGfxBase;
	struct Library            *ttb_P96Base;
	struct Library            *ttb_UtilityBase;
	struct Library            *ttb_LocaleBase;
	struct Library            *ttb_LayersBase;

	#ifdef __amigaos4__
	struct ExecIFace          *ttb_IExec;
	struct DOSIFace           *ttb_IDOS;
	struct GraphicsIFace      *ttb_IGraphics;
	struct CyberGfxIFace      *ttb_ICyberGfx;
	struct UtilityIFace       *ttb_IUtility;
	struct LocaleIFace        *ttb_ILocale;
	struct LayersIFace        *ttb_ILayers;
	#else
	struct Library            *ttb_MathIeeeSingBasBase;
	struct Library            *ttb_MathIeeeSingTransBase;
	#endif

	APTR                       ttb_SegList;
	FT_Library                 ttb_FTLib;
	struct List                ttb_DataBase;          /* system font database */
	struct MinList             ttb_MemoryCache;       /* list of CachedFont structures */
	struct SignalSemaphore    *ttb_Semaphore;
	struct MinList             ttb_EnvList;           /* list of environments (RastPorts) */
	struct List                ttb_FontList;
	UWORD                     *ttb_CodePage;          /* default encoding table */
	ULONG                      ttb_MemCacheSize;
	ULONG                      ttb_MemCacheLimit;
	APTR                       ttb_MemPool;
	BOOL                       ttb_InitFlag;
	ULONG                      ttb_DefGamma;          /* default gamma correction coefficent */

	UBYTE                      ttb_BlendLevel[256];
	UWORD                      ttb_BlendNext;
	struct TTEBlendTable      *ttb_Blend[TTE_BLEND_SLOTS];
	struct TTEBufSlot          ttb_BufPool[TTE_BUF_POOL];

	/* debug only */

	#ifdef TTR_DEBUG
	BPTR debug;
	#endif
};

/* RenderEnv flags */

#define REF_TRANSFORMED        0x0001
#define REF_AMIGAMETRICS       0x0002

#define TT_Encoding_Custom     0xFFFFFFFF    /* INTERNAL ONLY */

struct RenderEnv
{
	struct MinNode         re_Node;
	struct RastPort       *re_TargetRPort;
	struct ColorMap       *re_TargetCMap;
	struct LoadedFont     *re_LoadedFont;
	ULONG                  re_Antialias;
	ULONG                  re_Encoding;         /* XXX to Unicode encoding */
	ULONG (*re_GetNextChar)(struct TTEngineBase*, struct RenderEnv*, STRPTR*);
	UWORD                 *re_CustomEncTable;
	struct TextExtent      re_TextExtent;       /* for computing metrics */
	BYTE                   re_RenderMode;
	BYTE                   re_BitmapMode;
	BYTE                   re_DestBitmapType;
	UBYTE                  re_Transparency;
	UWORD                  re_Flags;
	UWORD                  re_SoftStyle;
	FT_Matrix              re_Matrix;
	ULONG                  re_EmboldenX;        /* 16.16 fraction of em */
	ULONG                  re_EmboldenY;
	ULONG                  re_ShearSin;         /* 16.16; 0 = upright */
	ULONG                  re_ShearCos;         /* 16.16; 0x10000 = upright */
	FLOAT                  re_ScaleX;           /* IEEE single; 1.0 = none */
	FLOAT                  re_ScaleY;
	BOOL                   re_HaveMatrixTag;    /* TT_Matrix overrides scale/shear */
	ULONG                  re_Foreground;
	ULONG                  re_Background;
	UBYTE                 *re_LutPens;          /* optional FG ramp; caller owns */
	ULONG                  re_LutPenCount;      /* 0 = Bayer dither on APen */
	ULONG                  re_PrintMode;        /* MorphOS TT_PrintMode (stored) */
	ULONG                  re_DestAlpha;        /* MorphOS TT_DestAlpha mode */
	BOOL                   re_UnicodeInitial;
	BOOL                   re_BigEndian;
	ULONG                  re_ForceFixed;
	ULONG                  re_GammaCf;
	UBYTE                  re_Gamma[256];       /* linear -> display: (i/255)^(1/gamma) */
	UBYTE                  re_AntiGamma[256];   /* display -> linear: (i/255)^gamma */
	APTR                   re_Pixmap;
	ULONG                  re_PixmapSize;
	APTR                   re_RenderBuffer;
	ULONG                  re_RendBufSize;
};


struct Parser
{
	LONG params[6];
	struct RDArgs *args;
	struct TTFamily *current_family;
};


struct TTFamily
{
	struct Node node;
	struct TTFamily *alias;
	struct List faces;
};


struct TTFont
{
	struct Node node;
	STRPTR filepath;
	WORD weight;
	WORD style;
	WORD smoothsmall;
	WORD smoothbig;
	BOOL fixed;
};

/* cached one glyph bitmap */

struct CachedBitmap
{
	struct MinNode   cb_Node;
	LONG             cb_AdvanceX;
	LONG             cb_AdvanceY;
	WORD             cb_OffsetX;
	WORD             cb_OffsetY;
	LONG             cb_LeftBearing;
	LONG             cb_RightBearing;
	LONG             cb_TopBearing;
	LONG             cb_BottomBearing;
	FT_Bitmap        cb_Bitmap;
	ULONG            cb_Index;
};

/* cached typeface of given size */

struct CachedSize
{
	struct MinNode   cs_Node;
	ULONG            cs_Users;
	UWORD            cs_PixelSize;
	struct MinList   cs_Bitmaps;    /* list of CachedBitmap structures */
};

/* cached multiple sizes of one face */

struct CachedFont
{
	struct MinNode   cf_Node;
	UBYTE           *cf_Name;
	struct MinList   cf_Sizes;      /* list of CachedSize structures */
};

/* Memory cache functions ("lib_cache.c")*/

/* Bold soft-style / embolden glyphs are cached with this bit ORed into pixel_mode.
 * Low 3 bits of the high nibble encode smear width (1..7) when CB_MODE_BOLD set. */
#define CB_MODE_BOLD  0x40
#define CB_MODE_SMEAR_SHIFT 3
#define CB_MODE_SMEAR_MASK  0x38

struct CachedBitmap *cache_add_bitmap(struct TTEngineBase *ttb, struct CachedSize *cs, FT_GlyphSlot glyph, ULONG index);
struct CachedBitmap *cache_add_bitmap_copy(struct TTEngineBase *ttb, struct CachedSize *cs,
	FT_GlyphSlot glyph, ULONG index, char mode, FT_Bitmap *bm,
	WORD offset_x, WORD offset_y, LONG advance_x, LONG advance_y);
struct CachedBitmap *cache_find_bitmap(struct TTEngineBase *ttb, struct CachedSize *cs, ULONG index, char mode);
void cache_flush_bitmap(struct TTEngineBase *ttb, struct CachedBitmap *cb);

struct CachedSize *cache_add_size(struct TTEngineBase *ttb, struct CachedFont *cf, UWORD size);
struct CachedSize *cache_find_size(struct TTEngineBase *ttb, struct CachedFont *cf, UWORD size);
void cache_flush_size(struct TTEngineBase *ttb, struct CachedSize *cs);

struct CachedFont *cache_add_font(struct TTEngineBase *ttb, char *name);
struct CachedFont *cache_find_font(struct TTEngineBase *ttb, char *name);
void cache_flush_font(struct TTEngineBase *ttb, struct CachedFont *cf);

void cache_flush_all(struct TTEngineBase *ttb);

/* Style / transform helpers (lib.c) for SetAttrs, GetPixmap, glyph queries. */
void init_style_defaults(struct RenderEnv *re);
void rebuild_render_matrix(struct RenderEnv *re);
ULONG apply_style_tags(struct TTEngineBase *ttb, struct RenderEnv *re,
	struct TagItem *taglist);

/* Char → glyph index; applies Windows Symbol bias when LFF_SYMBOL. */
ULONG tte_char_index(struct LoadedFont *lf, ULONG code);

/* cliprects hook message */

struct CRHookMsg
{
	struct Layer *layer;
	struct Rectangle bounds;
	LONG offsetx;
	LONG offsety;
};

/* RastPort alphablending functions ("lib_blend.c") */

struct Rgb
{
	UBYTE r;
	UBYTE g;
	UBYTE b;
};

void get_rp_fgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest);
void get_rp_bgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest);
UBYTE blend(UBYTE *g, UBYTE *ag, UBYTE bg, UBYTE fg, UBYTE a);

void draw_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void draw_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void blend_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void blend_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void blend_jam1_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void blend_jam2_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void transp_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void transp_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void transp_jam1_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);
void transp_jam2_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y);


/* structure passed to dirblit_xxxxx() functions */

struct DirBlitData
{
	struct TTEngineBase *ttb;
	struct TT_Pixmap *px;
	struct RenderEnv *re;
	LONG srcx;                  // source coordinates
	LONG srcy;                  // source coordinates
	APTR bitmap_base;
	LONG bitmap_mod;            // in bytes
	struct Rectangle bounds;    // screen coordinates
	BOOL background;            // JAM2 if true
	BOOL xor;                   // COMPLEMENT if true
};


/* user data structure passed to cliprects hook */

struct CrhUData
{
	struct TTEngineBase *ttb; // the library base
	struct TT_Pixmap *px;     // the pixmap with string to blit
	struct RenderEnv *re;     // rendering environment for blit mode
	LONG srcx;								// left edge of the string rectangle in RastPort
	LONG srcy;                // top edge of the string rectangle in RastPort
	void(*blitfunc)(struct DirBlitData*);
};


/* cliprects hook functions */

void dirblit_bgra32(struct DirBlitData*);
void dirblit_argb32(struct DirBlitData*);
void dirblit_rgba32(struct DirBlitData*);


/* API functions ("lib.c") */

#ifdef __amigaos4__

struct TTEngineBase *LibOpen(struct LibraryManagerInterface *Self, ULONG version);
APTR LibClose(struct LibraryManagerInterface *Self);
APTR LibExpunge(struct LibraryManagerInterface *Self);

APTR                 VARARGS68K _TTEngine_TT_OpenFontA(struct TTEngineIFace *, struct TagItem * taglist);
APTR                 VARARGS68K _TTEngine_TT_OpenFont(struct TTEngineIFace *, ...);
BOOL                 VARARGS68K _TTEngine_TT_SetFont(struct TTEngineIFace *, struct RastPort * rp, APTR font);
VOID                 VARARGS68K _TTEngine_TT_CloseFont(struct TTEngineIFace *, APTR font);
VOID                 VARARGS68K _TTEngine_TT_Text(struct TTEngineIFace *, struct RastPort * rp, APTR string, ULONG count);
ULONG                VARARGS68K _TTEngine_TT_SetAttrsA(struct TTEngineIFace *, struct RastPort * rp, struct TagItem * taglist);
ULONG                VARARGS68K _TTEngine_TT_SetAttrs(struct TTEngineIFace *, struct RastPort * rp, ...);
ULONG                VARARGS68K _TTEngine_TT_GetAttrsA(struct TTEngineIFace *, struct RastPort * rp, struct TagItem * taglist);
ULONG                VARARGS68K _TTEngine_TT_GetAttrs(struct TTEngineIFace *, struct RastPort * rp, ...);
ULONG                VARARGS68K _TTEngine_TT_TextLength(struct TTEngineIFace *, struct RastPort * rp, APTR string, ULONG count);
ULONG                VARARGS68K _TTEngine_TT_CharPositions(struct TTEngineIFace *, struct RastPort * rp, APTR string, ULONG count, FLOAT *positions);
VOID                 VARARGS68K _TTEngine_TT_TextExtent(struct TTEngineIFace *, struct RastPort * rp, APTR string, WORD count, struct TextExtent * te);
ULONG                VARARGS68K _TTEngine_TT_TextFit(struct TTEngineIFace *, struct RastPort * rp, APTR string, UWORD count, struct TextExtent * te, struct TextExtent * tec, WORD dir, UWORD cwidth, UWORD cheight);
struct TT_Pixmap *   VARARGS68K _TTEngine_TT_GetPixmapA(struct TTEngineIFace *, APTR font, APTR string, ULONG count, struct TagItem * taglist);
struct TT_Pixmap *   VARARGS68K _TTEngine_TT_GetPixmap(struct TTEngineIFace *, APTR font, APTR string, ULONG count, ...);
VOID                 VARARGS68K _TTEngine_TT_FreePixmap(struct TTEngineIFace *, struct TT_Pixmap * pixmap);
VOID                 VARARGS68K _TTEngine_TT_ReleaseRastPort(struct TTEngineIFace *, struct RastPort * rp);
#define _TTEngine_TT_DoneRastPort _TTEngine_TT_ReleaseRastPort

#elif __MORPHOS__

struct TTEngineBase *LibOpen(void);
LONG LibClose(void);
APTR LibExpunge(void);
APTR MyLibExpunge(struct TTEngineBase *ttb);
LONG LibReserved(void);

APTR tt_OpenFontA(void);
BOOL tt_SetFont(void);
void tt_CloseFont(void);
void tt_Text(void);
ULONG tt_SetAttrsA(void);
ULONG tt_GetAttrsA(void);
ULONG tt_TextLength(void);
ULONG tt_CharPositions(void);
void tt_TextExtent(void);
ULONG tt_TextFit(void);
struct TT_Pixmap *tt_GetPixmapA(void);
void tt_FreePixmap(void);
void tt_ReleaseRastPort(void);
#define tt_DoneRastPort tt_ReleaseRastPort /* MorphOS name */

#else

__ASM__ __SAVE_DS__ struct TTEngineBase *LibInit(
	__REG__(a0, APTR seglist),
	__REG__(a6, struct Library *sysb));
__ASM__ __SAVE_DS__ struct TTEngineBase *LibOpen(
	__REG__(a6, struct TTEngineBase *ttb));
__ASM__ __SAVE_DS__ LONG LibClose(
	__REG__(a6, struct TTEngineBase *ttb));
__ASM__ __SAVE_DS__ APTR LibExpunge(
	__REG__(a6, struct TTEngineBase *ttb));
__ASM__ LONG LibReserved(void);

__ASM__ __SAVE_DS__ APTR tt_OpenFontA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, struct TagItem *taglist));
__ASM__ __SAVE_DS__ BOOL tt_SetFont(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR font));
__ASM__ __SAVE_DS__ void tt_CloseFont(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, APTR font));
__ASM__ __SAVE_DS__ void tt_Text(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR string),
	__REG__(d0, ULONG count));
__ASM__ __SAVE_DS__ ULONG tt_SetAttrsA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, struct TagItem *taglist));
__ASM__ __SAVE_DS__ ULONG tt_GetAttrsA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, struct TagItem *taglist));
__ASM__ __SAVE_DS__ ULONG tt_TextLength(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR string),
	__REG__(d0, ULONG count));
__ASM__ __SAVE_DS__ ULONG tt_CharPositions(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR string),
	__REG__(d0, ULONG count),
	__REG__(a2, FLOAT *positions));
__ASM__ __SAVE_DS__ void tt_TextExtent(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR string),
	__REG__(d0, WORD count),
	__REG__(a2, struct TextExtent *te));
__ASM__ __SAVE_DS__ ULONG tt_TextFit(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp),
	__REG__(a0, APTR string),
	__REG__(d0, UWORD count),
	__REG__(a2, struct TextExtent *te),
	__REG__(a3, struct TextExtent *tec),
	__REG__(d1, WORD dir),
	__REG__(d2, UWORD cwidth),
	__REG__(d3, UWORD cheight));
__ASM__ __SAVE_DS__ struct TT_Pixmap *tt_GetPixmapA(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, APTR font),
	__REG__(a2, APTR string),
	__REG__(d0, ULONG count),
	__REG__(a0, struct TagItem *taglist));
__ASM__ __SAVE_DS__ void tt_FreePixmap(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a0, struct TT_Pixmap *pixmap));
__ASM__ __SAVE_DS__ void tt_ReleaseRastPort(
	__REG__(a6, struct TTEngineBase *ttb),
	__REG__(a1, struct RastPort *rp));

#endif /* #ifdef __MORPHOS__ */

#endif
