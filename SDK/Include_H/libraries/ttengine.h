#ifndef LIBRARIES_TTENGINE_H
#define LIBRARIES_TTENGINE_H

/* $VER: ttengine.h 7.5 (14.12.2026) (c) by Grzegorz Kraszewski 2002 - 2005.
 * Updated by amigazen project in 2026.
 *
 * Tag IDs and LVO order through TT_CharPositions match MorphOS ttengine.h
 * 10.15 (Kraszewski / Sintonen). Amigazen extensions start at 0x6EDA0040.
 * TT_ScaleX/Y remain IEEE single (original Kraszewski ABI); MorphOS documents
 * ScaleX as 16.16 — do not mix those encodings.
 */

#define TTENGINENAME "ttengine.library"
#define TTENGINEVERSION 7
#define TTENGINEMINVERSION 6

/* Tags */

/* Tags applicability legend: */
/* O - TT_OpenFont() */
/* G - TT_GetAttrs() */
/* S - TT_SetAttrs() */
/* P - TT_GetPixmap() */

/* ---- name -------------------- value ----- applicability */

#define TT_FontFile             0x6EDA0000    /* OG.. */

#define TT_FontStyle            0x6EDA0001    /* OG.. */

#define TT_FontStyle_Regular    0
#define TT_FontStyle_Italic     1

#define TT_FamilyTable          0x6EDA0002    /* O... */
#define TT_FontSize             0x6EDA0003    /* OG.. */

#define TT_FontWeight           0x6EDA0004    /* OG.. */

#define TT_FontWeight_Normal    400
#define TT_FontWeight_Bold      700

#define TT_ColorMap             0x6EDA0005    /* O... */
#define TT_Screen               0x6EDA0006    /* O... */
#define TT_Window               0x6EDA0007    /* O... */
#define TT_FontAscender         0x6EDA0008    /* .G.. */
#define TT_FontDescender        0x6EDA0009    /* .G.. */

#define TT_Antialias            0x6EDA000F    /* .GSP */

#define TT_Antialias_Auto       0
#define TT_Antialias_Off        1
#define TT_Antialias_On         2

#define TT_Encoding             0x6EDA0010    /* .GSP */

/* All encoding numbers (excluding TT_Encoding_Default) are equal to IANA */
/* registered encoding numbers                                            */

#define TT_Encoding_System      -3            /* Same encoding as MIBENUM_SYSTEM (MorphOS V10) */
#define TT_Encoding_System_UTF8 -1            /* locale.library/DecodeUTF8() (MorphOS V8) */
#define TT_Encoding_Default     0             /* use ENV:ttfcodepage or ISO-8859-1 if not found */
#define TT_Encoding_ISO8859_1   4             /* Western Europe and US */
#define TT_Encoding_ISO8859_2   5             /* Eastern Europe */
#define TT_Encoding_ISO8859_3   6
#define TT_Encoding_ISO8859_4   7
#define TT_Encoding_ISO8859_5   8
#define TT_Encoding_ISO8859_6   9
#define TT_Encoding_ISO8859_7   10
#define TT_Encoding_ISO8859_8   11
#define TT_Encoding_ISO8859_9   12
#define TT_Encoding_ISO8859_10  13
#define TT_Encoding_ISO8859_11  14
#define TT_Encoding_ISO8859_13  109
#define TT_Encoding_ISO8859_14  110
#define TT_Encoding_ISO8859_15  111
#define TT_Encoding_ISO8859_16  112
#define TT_Encoding_UTF16_BE    1013
#define TT_Encoding_UTF32_BE    1018
#define TT_Encoding_UTF8        106
#define TT_Encoding_UTF16_LE    1014
#define TT_Encoding_UTF32_LE    1019
#define TT_Encoding_UTF16       1015
#define TT_Encoding_UTF32       1017

#define TT_FontName             0x6EDA0011    /* .G.. */
#define TT_FamilyName           0x6EDA0012    /* .G.. */
#define TT_SubfamilyName        0x6EDA0013    /* .G.. */
#define TT_Transparency         0x6EDA0014    /* .GS.  from 0 to 255 */

#define TT_Transparency_UseRastPort  0xFFFFFF00 /* MorphOS V10.15 */

#define TT_ScaleX               0x6EDA0015    /* ..SP  IEEE float (V4; MorphOS docs say 16.16) */
#define TT_ScaleY               0x6EDA0016    /* ..SP  IEEE float (V7.4) */

#define TT_SoftStyle            0x6EDA0017    /* ..SP (V5) */

#define TT_SoftStyle_None           0x0000
#define TT_SoftStyle_Underlined     0x0001
#define TT_SoftStyle_DblUnderlined  0x0002
#define TT_SoftStyle_Overstriked    0x0004
#define TT_SoftStyle_DblOverstriked 0x0008
#define TT_SoftStyle_Bolded         0x0010  /* algorithmic smear bold (amigazen) */

#define TT_Foreground           0x6EDA0018    /* ..S.  foreground RGB value*/

#define TT_Foreground_UseRastPort  0xFFFFFFFF

#define TT_Background           0x6EDA0019    /* ..S.  background RGB value*/

#define TT_Background_UseRastPort  0xFFFFFFFF

#define TT_FontMaxTop           0x6EDA001E    /* .G.. */
#define TT_FontMaxBottom        0x6EDA001F    /* .G.. */
#define TT_FontDesignHeight     0x6EDA0020    /* .G.. */
#define TT_FontRealAscender     0x6EDA0021    /* .G.. */
#define TT_FontRealDescender    0x6EDA0022    /* .G.. */
#define TT_FontAccentedAscender 0x6EDA0023    /* .G.. */
#define TT_CustomEncoding       0x6EDA0024    /* ..SP */
#define TT_Gamma                0x6EDA0025    /* .GS. */  /* gettable from V7.2 */
#define TT_FontBaseline         TT_FontMaxTop             /* V6.7 */
#define TT_FontFixedWidth       0x6EDA0026    /* OG.. */  /* V6.7 */
#define TT_FontHeight           0x6EDA0027    /* .G.. */  /* V6.7 */
#define TT_FontWidth            0x6EDA0028    /* .G.. */  /* V6.7 */
#define TT_DiskFontMetrics      0x6EDA0029    /* ..SP */  /* V6.7 */
#define TT_ForceFixedWidth      0x6EDA0030    /* ..SP */  /* V7.2 */

/* Open a face from an in-memory SFNT (TrueType / OpenType) buffer (amigazen).
 * TT_FontMemory is a pointer to the bytes; TT_FontMemorySize is the length.
 * The buffer must remain valid until the last TT_CloseFont() of that face.
 * When set, TT_FontMemory overrides TT_FontFile and the family database.
 * IDs 0x6EDA0031/0032 are unused on MorphOS 10.15.
 */
#define TT_FontMemory           0x6EDA0031    /* O... */
#define TT_FontMemorySize       0x6EDA0032    /* O... */

/* MorphOS-reserved tags (accept/store; full behaviour is MorphOS-specific). */
#define TT_PrintMode            0x6EDA0033    /* .GS. */  /* MorphOS V10.10 */
#define TT_DestAlpha            0x6EDA0034    /* .GS. */  /* MorphOS V10.14 */

#define TT_DestAlpha_UseRastPort 0 /* Set alpha according to current rpattrs (default) */
#define TT_DestAlpha_One         1 /* Set alpha to all ones 0xff */
#define TT_DestAlpha_Dst         2 /* Keep destination alpha unchanged */
#define TT_DestAlpha_Src         3 /* Use source alpha */
#define TT_DestAlpha_Mix         4 /* Mix source alpha with destination */

/* Amigazen extensions — start after MorphOS 10.15 public tag range. */
#define TT_FaceIndex            0x6EDA0040    /* O... */  /* TTC face index (default 0) */

/* Diskfont-compatible algorithmic style. Values are 16.16 fractions
 * of the em (same encoding as OT_EmboldenX/Y and OT_ShearSin/Cos). */
#define TT_EmboldenX            0x6EDA0041    /* ..SP */
#define TT_EmboldenY            0x6EDA0042    /* ..SP */
#define TT_ShearSin             0x6EDA0043    /* ..SP */
#define TT_ShearCos             0x6EDA0044    /* ..SP */

/* Optional full 2×2 16.16 matrix (pointer to struct TT_MatrixData).
 * Named differently from the TT_Matrix tag so the #define does not
 * expand inside "struct TT_Matrix". Overrides ScaleX/Y/Shear when set. */
struct TT_MatrixData
{
	LONG ttm_Xx;   /* 16.16 */
	LONG ttm_Xy;
	LONG ttm_Yx;
	LONG ttm_Yy;
};
#define TTENGINE_HAS_MATRIXDATA 1

#define TT_Matrix               0x6EDA0045    /* ..SP */

/* LUT soft edges: optional pen ramp for DEST_LUT blit. pens[0] is
 * lightest / nearest background, pens[n-1] is foreground. Count < 2 →
 * ordered dither onto APen. Caller owns the array for the env lifetime. */
#define TT_LutPens              0x6EDA0046    /* ..S.  UBYTE * */
#define TT_LutPenCount          0x6EDA0047    /* ..S.  ULONG  */

/* Structure returned by TT_GetPixmap() (V5)*/

struct TT_Pixmap
{
	ULONG     ttp_Size;       /* size of the structure including this field */
	ULONG     ttp_Width;      /* also equal to bytes per row */
	ULONG     ttp_Height;     /* number of rows */
	UBYTE    *ttp_Data;       /* grayscale pixmap data */
};

/* Single-glyph query results (amigazen). Advances and bearings are pixels. */
#define TTENGINE_HAS_GLYPHMAP 1

struct TT_GlyphMetrics
{
	ULONG tgm_Size;
	LONG  tgm_AdvanceX;
	LONG  tgm_AdvanceY;
	WORD  tgm_OffsetX;
	WORD  tgm_OffsetY;
	LONG  tgm_LeftBearing;
	LONG  tgm_RightBearing;
	LONG  tgm_TopBearing;
	LONG  tgm_BottomBearing;
};

struct TT_GlyphMap
{
	ULONG  tgg_Size;
	UWORD  tgg_Width;
	UWORD  tgg_Height;
	UWORD  tgg_Modulo;     /* bytes per row */
	WORD   tgg_OffsetX;
	WORD   tgg_OffsetY;
	LONG   tgg_AdvanceX;
	UBYTE *tgg_BitMap;     /* 1-bit when antialias is off */
};

/* font requester attributes (V6) */

                                            /* type,             default value     */

#define TTRQ_Window             0x6EDA2000  /* struct Window*,   NULL              */
#define TTRQ_PubScreenName      0x6EDA2001  /* STRPTR,           NULL [Workbench]  */
#define TTRQ_Screen             0x6EDA2002  /* struct Screen*,   NULL              */
#define TTRQ_SleepWindow        0x6EDA2003  /* BOOL,             FALSE             */
#define TTRQ_TitleText          0x6EDA2004  /* STRPTR,           "Select TrueType font" or localized */
#define TTRQ_PositiveText       0x6EDA2005  /* STRPTR,           "OK" or localized */
#define TTRQ_NegativeText       0x6EDA2006  /* STRPTR,           "Cancel" or localized */
#define TTRQ_InitialLeftEdge    0x6EDA2007  /* WORD,             centered on screen */
#define TTRQ_InitialTopEdge     0x6EDA2008  /* WORD,             centered on screen */
#define TTRQ_InitialWidth       0x6EDA2009  /* WORD,             max(200, 25% of sceeen width) */
#define TTRQ_InitialHeight      0x6EDA200A  /* WORD,             max(200, 50% of screen height) */
#define TTRQ_DoSizes            0x6EDA200B  /* BOOL,             TRUE              */
#define TTRQ_DoWeight           0x6EDA200C  /* BOOL,             FALSE             */
#define TTRQ_DoStyle            0x6EDA200D  /* BOOL,             FALSE             */
#define TTRQ_Activate           0x6EDA200E  /* BOOL,             TRUE              */
#define TTRQ_InitialSize        0x6EDA200F  /* LONG,             0 [no size]       */
#define TTRQ_InitialName        0x6EDA2010  /* STRPTR,           NULL [no name]    */
#define TTRQ_InitialStyle       0x6EDA2011  /* LONG,             TT_FontStyle_Regular */
#define TTRQ_DoPreview          0x6EDA2012  /* BOOL,             FALSE             */
#define TTRQ_FixedWidthOnly     0x6EDA2013  /* BOOL,             FALSE             */

#endif /* LIBRARIES_TTENGINE_H */
