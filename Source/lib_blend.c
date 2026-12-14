/* TTEngine alphablending and monochrome imposing functions */

#define __NOLIBBASE__

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>

#include "lib.h"
#include <math.h>

//==========================================================================================================================================================
// get_rp_fgcolor()
//==========================================================================================================================================================

void get_rp_fgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest)
{
	USELIB(GfxBase, IGraphics, GraphicsIFace);

	ULONG tcolor[3];
	struct RastPort *rp = re->re_TargetRPort;
	struct ColorMap *cm = re->re_TargetCMap;

	if ((re->re_DestBitmapType == DEST_LUT) || (re->re_Foreground == TT_Foreground_UseRastPort))
	{
		GetRGB32(cm, GetAPen(rp), 1, tcolor);
		dest->r = tcolor[0] >> 24;
		dest->g = tcolor[1] >> 24;
		dest->b = tcolor[2] >> 24;
//		kprintf("TTE: get_rp_fgcolor() from APen of RPort $%08lx: active pen %ld, rgb $00%02lx%02lx%02lx.\n", rp, GetAPen(rp), dest->r, dest->g, dest->b);
	}
	else
	{
		dest->r = (re->re_Foreground & 0x00FF0000) >> 16;
		dest->g = (re->re_Foreground & 0x0000FF00) >> 8;
		dest->b = (re->re_Foreground & 0x000000FF);
//		kprintf("TTE: get_rp_fgcolor() from REnv: rgb $%08lx.\n", re->re_Foreground);
	}
}

//==========================================================================================================================================================
// get_rp_bgcolor()
//==========================================================================================================================================================

void get_rp_bgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest)
{
	USELIB(GfxBase, IGraphics, GraphicsIFace);

	ULONG tcolor[3];
	struct RastPort *rp = re->re_TargetRPort;
	struct ColorMap *cm = re->re_TargetCMap;

	if (re->re_DestBitmapType == DEST_LUT || re->re_Background == TT_Background_UseRastPort)
	{
		GetRGB32(cm, GetBPen(rp), 1, tcolor);
		dest->r = tcolor[0] >> 24;
		dest->g = tcolor[1] >> 24;
		dest->b = tcolor[2] >> 24;
	}
	else
	{
		dest->r = (re->re_Background & 0x00FF0000) >> 16;
		dest->g = (re->re_Background & 0x0000FF00) >> 8;
		dest->b = (re->re_Background & 0x000000FF);
	}
}

//==========================================================================================================================================================
// expand_render_buffer() — kept for ReleaseRastPort / env-owned buffer fallback
//==========================================================================================================================================================

static BOOL expand_render_buffer(struct TTEngineBase *ttb, struct RenderEnv *re, ULONG new_size)
{
	USESYSBASE;

	if (re->re_RenderBuffer)
	{
		FreePooled(ttb->ttb_MemPool, re->re_RenderBuffer, re->re_RendBufSize);
	}

	re->re_RenderBuffer = NULL;
	re->re_RendBufSize = 0;

	if ((re->re_RenderBuffer = AllocPooled(ttb->ttb_MemPool, new_size)))
	{
		re->re_RendBufSize = new_size;
		return TRUE;
	}
	return FALSE;
}

//==========================================================================================================================================================
// Shared render-buffer pool - lease of a few ARGB buffers).
//==========================================================================================================================================================

APTR lease_render_buffer(struct TTEngineBase *ttb, ULONG need, ULONG *got)
{
	USESYSBASE;
	ULONG i;
	ULONG best;
	ULONG best_size;
	APTR buf;

	if (need < TTE_BUF_DEFAULT)
		need = TTE_BUF_DEFAULT;

	ObtainSemaphore(ttb->ttb_Semaphore);

	best = TTE_BUF_POOL;
	best_size = 0xFFFFFFFFUL;
	for (i = 0; i < TTE_BUF_POOL; i++) {
		if (ttb->ttb_BufPool[i].busy)
			continue;
		if (ttb->ttb_BufPool[i].buf != NULL &&
		    ttb->ttb_BufPool[i].size >= need &&
		    ttb->ttb_BufPool[i].size < best_size) {
			best = i;
			best_size = ttb->ttb_BufPool[i].size;
		}
	}
	if (best < TTE_BUF_POOL) {
		ttb->ttb_BufPool[best].busy = 1;
		buf = ttb->ttb_BufPool[best].buf;
		if (got != NULL)
			*got = ttb->ttb_BufPool[best].size;
		ReleaseSemaphore(ttb->ttb_Semaphore);
		return buf;
	}

	for (i = 0; i < TTE_BUF_POOL; i++) {
		if (ttb->ttb_BufPool[i].busy)
			continue;
		if (ttb->ttb_BufPool[i].buf != NULL) {
			FreePooled(ttb->ttb_MemPool, ttb->ttb_BufPool[i].buf,
				ttb->ttb_BufPool[i].size);
			ttb->ttb_BufPool[i].buf = NULL;
			ttb->ttb_BufPool[i].size = 0;
		}
		buf = AllocPooled(ttb->ttb_MemPool, need);
		if (buf == NULL) {
			ReleaseSemaphore(ttb->ttb_Semaphore);
			return NULL;
		}
		ttb->ttb_BufPool[i].buf = buf;
		ttb->ttb_BufPool[i].size = need;
		ttb->ttb_BufPool[i].busy = 1;
		if (got != NULL)
			*got = need;
		ReleaseSemaphore(ttb->ttb_Semaphore);
		return buf;
	}

	/* All slots busy: caller falls back to the env-owned buffer. */
	ReleaseSemaphore(ttb->ttb_Semaphore);
	return NULL;
}

void release_render_buffer(struct TTEngineBase *ttb, APTR buf)
{
	USESYSBASE;
	ULONG i;

	if (buf == NULL)
		return;

	ObtainSemaphore(ttb->ttb_Semaphore);
	for (i = 0; i < TTE_BUF_POOL; i++) {
		if (ttb->ttb_BufPool[i].buf == buf) {
			ttb->ttb_BufPool[i].busy = 0;
			ReleaseSemaphore(ttb->ttb_Semaphore);
			return;
		}
	}
	ReleaseSemaphore(ttb->ttb_Semaphore);
	/* Temporary buffer: size unknown here — callers must not mark high bit
	 * without storing size. Use env buffer fallback path instead. */
}

//==========================================================================================================================================================
// 32-level blend LUT (gamma baked at build time).
//==========================================================================================================================================================

/*
 * Exact gamma-correct channel blend (fallback / table builder):
 *   linear = AntiGamma[bg]*(1-a) + AntiGamma[fg]*a
 *   out    = Gamma[linear]
 */
UBYTE blend(UBYTE *g, UBYTE *ag, UBYTE bg, UBYTE fg, UBYTE a)
{
	ULONG lin;

	lin = ((ULONG)ag[bg] * (255 - a) + (ULONG)ag[fg] * (ULONG)a) >> 8;
	return g[(UBYTE)lin];
}

struct TTEBlendTable *blend_table_for(struct TTEngineBase *ttb, struct RenderEnv *re,
	const struct Rgb *fg)
{
	USESYSBASE;
	ULONG key;
	ULONG i;
	ULONG c;
	ULONG v;
	ULONG l;
	UBYTE a;
	struct TTEBlendTable *bt;
	UBYTE *g;
	UBYTE *ag;

	key = ((ULONG)fg->r << 16) | ((ULONG)fg->g << 8) | (ULONG)fg->b;
	for (i = 0; i < TTE_BLEND_SLOTS; i++) {
		bt = ttb->ttb_Blend[i];
		if (bt != NULL && bt->key == key && bt->gamma_cf == re->re_GammaCf)
			return bt;
	}

	i = ttb->ttb_BlendNext;
	ttb->ttb_BlendNext = (UWORD)((i + 1) % TTE_BLEND_SLOTS);
	bt = ttb->ttb_Blend[i];
	if (bt == NULL) {
		bt = (struct TTEBlendTable *)AllocPooled(ttb->ttb_MemPool,
			sizeof(struct TTEBlendTable));
		ttb->ttb_Blend[i] = bt;
		if (bt == NULL)
			return NULL;
	}

	g = re->re_Gamma;
	ag = re->re_AntiGamma;
	for (c = 0; c < 3; c++) {
		UBYTE fgc;

		if (c == 0)
			fgc = fg->r;
		else if (c == 1)
			fgc = fg->g;
		else
			fgc = fg->b;
		for (v = 0; v < 256; v++) {
			for (l = 0; l <= TTE_BLEND_LEVELS; l++) {
				a = (UBYTE)((l * 255) / TTE_BLEND_LEVELS);
				bt->t[c][l][v] = blend(g, ag, (UBYTE)v, fgc, a);
			}
		}
	}
	bt->key = key;
	bt->gamma_cf = re->re_GammaCf;
	return bt;
}

/* Lease a buffer for one blend call; fall back to the env-owned buffer. */
static APTR prepare_blend_buffer(struct TTEngineBase *ttb, struct RenderEnv *re,
	ULONG bufsize, ULONG *leased)
{
	APTR buf;

	*leased = 0;
	buf = lease_render_buffer(ttb, bufsize, NULL);
	if (buf != NULL) {
		*leased = 1;
		return buf;
	}
	if (bufsize > re->re_RendBufSize) {
		if (!expand_render_buffer(ttb, re, bufsize))
			return NULL;
	}
	return re->re_RenderBuffer;
}

//==========================================================================================================================================================
// blend_jam1()
//==========================================================================================================================================================

void blend_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re, LONG x, LONG y)
{
	USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
	ULONG ix, iy;
	ULONG bufsize;
	ULONG leased;
	UBYTE *src;
	UBYTE *dst;
	UBYTE *g;
	UBYTE *ag;
	UBYTE *buf;
	UBYTE pix;
	UBYTE lev;
	struct Rgb fg;
	struct TTEBlendTable *bt;
	const UBYTE *lv;
	struct RastPort *rp = re->re_TargetRPort;

	g = re->re_Gamma;
	ag = re->re_AntiGamma;
	get_rp_fgcolor(ttb, re, &fg);
	bt = blend_table_for(ttb, re, &fg);
	lv = ttb->ttb_BlendLevel;

	bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
	buf = (UBYTE *)prepare_blend_buffer(ttb, re, bufsize, &leased);
	if (buf == NULL)
		return;

	/* JAM1 must read the destination; prefer JAM2 when the fill is known. */
	ReadPixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG), rp, x, y,
		px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

	src = px->ttp_Data;
	dst = buf;

	for (ix = 0; ix < px->ttp_Width; ix++)
	{
		for (iy = 0; iy < px->ttp_Height; iy++)
		{
			/* Byte stores only: avoid bfins/bfextu on 68020 / WinUAE JIT. */
			*dst++ = 0x00;
			pix = *src++;

			if (pix == 0)
			{
				dst += 3;
			}
			else if (pix == 0xFF)
			{
				*dst++ = fg.r;
				*dst++ = fg.g;
				*dst++ = fg.b;
			}
			else if (bt != NULL)
			{
				lev = lv[pix];
				dst[0] = bt->t[0][lev][dst[0]];
				dst[1] = bt->t[1][lev][dst[1]];
				dst[2] = bt->t[2][lev][dst[2]];
				dst += 3;
			}
			else
			{
				*dst++ = blend(g, ag, *dst, fg.r, pix);
				*dst++ = blend(g, ag, *dst, fg.g, pix);
				*dst++ = blend(g, ag, *dst, fg.b, pix);
			}
		}
	}

	WritePixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG), rp, x, y,
		px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
	if (leased)
		release_render_buffer(ttb, buf);
}

//==========================================================================================================================================================
// blend_jam2()
//==========================================================================================================================================================

VOID blend_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    ULONG leased;
    UBYTE *src, *dst, *g, *ag, *buf;
    UBYTE pix, lev;
    struct Rgb fg, bg;
    struct TTEBlendTable *bt;
    const UBYTE *lv;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;
    get_rp_fgcolor(ttb, re, &fg);
    get_rp_bgcolor(ttb, re, &bg);
    bt = blend_table_for(ttb, re, &fg);
    lv = ttb->ttb_BlendLevel;

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    buf = (UBYTE *)prepare_blend_buffer(ttb, re, bufsize, &leased);
    if (buf == NULL)
      return;

    /* No ReadPixelArray: background comes from the pens. */
    src = px->ttp_Data;
    dst = buf;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0)
              {
                *dst++ = bg.r;
                *dst++ = bg.g;
                *dst++ = bg.b;
              }
            else if (pix == 0xFF)
              {
                *dst++ = fg.r;
                *dst++ = fg.g;
                *dst++ = fg.b;
              }
            else if (bt != NULL)
              {
                lev = lv[pix];
                *dst++ = bt->t[0][lev][bg.r];
                *dst++ = bt->t[1][lev][bg.g];
                *dst++ = bt->t[2][lev][bg.b];
              }
            else
              {
                *dst++ = blend (g, ag, bg.r, fg.r, pix);
                *dst++ = blend (g, ag, bg.g, fg.g, pix);
                *dst++ = blend (g, ag, bg.b, fg.b, pix);
              }
          }
      }

    WritePixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
    if (leased)
      release_render_buffer(ttb, buf);
  }

///
/// blend_jam1_xor()

VOID blend_jam1_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    ULONG leased;
    UBYTE *src, *dst, *g, *ag, *buf;
    UBYTE pix;
    struct Rgb fg;
    struct RastPort *rp = re->re_TargetRPort;
    UBYTE g1[256];

    /* COMPLEMENT/XOR: keep linear identity tables; gamma encode/decode
     * of XOR'd display pixels is nonsensical. Do not use the gamma LUT. */
    for (ix = 0; ix < 256; ix++) g1[ix] = ix;

    g = g1;
    ag = g1;

    get_rp_fgcolor(ttb, re, &fg);

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    buf = (UBYTE *)prepare_blend_buffer(ttb, re, bufsize, &leased);
    if (buf == NULL)
      return;

    ReadPixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    src = px->ttp_Data;
    dst = buf;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00) dst += 3;
            else if (pix == 0xFF)
              {
                *dst++ ^= fg.r;
                *dst++ ^= fg.g;
                *dst++ ^= fg.b;
              }
            else
              {
                *dst++ ^= blend (g, ag, 0, fg.r, pix);
                *dst++ ^= blend (g, ag, 0, fg.g, pix);
                *dst++ ^= blend (g, ag, 0, fg.b, pix);
              }
          }
      }

    WritePixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
    if (leased)
      release_render_buffer(ttb, buf);
  }

///
/// blend_jam2_xor()

VOID blend_jam2_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    ULONG leased;
    UBYTE *src, *dst, *g, *ag, *buf;
    UBYTE pix, lev;
    struct Rgb fg, bg;
    struct TTEBlendTable *bt;
    const UBYTE *lv;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;

    get_rp_fgcolor(ttb, re, &fg);
    get_rp_bgcolor(ttb, re, &bg);
    bt = blend_table_for(ttb, re, &fg);
    lv = ttb->ttb_BlendLevel;

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    buf = (UBYTE *)prepare_blend_buffer(ttb, re, bufsize, &leased);
    if (buf == NULL)
      return;

    ReadPixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    src = px->ttp_Data;
    dst = buf;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00)
              {
                *dst++ ^= bg.r;
                *dst++ ^= bg.g;
                *dst++ ^= bg.b;
              }
            else if (pix == 0xFF)
              {
                *dst++ ^= fg.r;
                *dst++ ^= fg.g;
                *dst++ ^= fg.b;
              }
            else if (bt != NULL)
              {
                lev = lv[pix];
                *dst++ ^= bt->t[0][lev][bg.r];
                *dst++ ^= bt->t[1][lev][bg.g];
                *dst++ ^= bt->t[2][lev][bg.b];
              }
            else
              {
                *dst++ ^= blend (g, ag, bg.r, fg.r, pix);
                *dst++ ^= blend (g, ag, bg.g, fg.g, pix);
                *dst++ ^= blend (g, ag, bg.b, fg.b, pix);
              }
          }
      }

    WritePixelArray(buf, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
    if (leased)
      release_render_buffer(ttb, buf);
  }

///
/// lut_plot_coverage() — gray coverage → APen dither or LutPens ramp

/* 4×4 ordered dither thresholds scaled to 0..255. */
static const UBYTE tte_bayer4[4][4] = {
	{  0, 128,  32, 160 },
	{192,  64, 224,  96 },
	{ 48, 176,  16, 144 },
	{240, 112, 208,  80 }
};

/* Needs ttb so SAS/C proto macros see GfxBase via USELIB. */
static void lut_plot_coverage(struct TTEngineBase *ttb, struct RastPort *rp,
	LONG x, LONG y, ULONG ix, ULONG iy, UBYTE cover, UBYTE *pens,
	ULONG pencount, BOOL invert)
{
	USELIB(GfxBase, IGraphics, GraphicsIFace);
	UBYTE thr;
	ULONG idx;

	if (invert)
		cover = (UBYTE)(255 - cover);
	if (cover == 0)
		return;

	if (pens != NULL && pencount >= 2) {
		/* pens[0] ≈ background / lightest, pens[n-1] = foreground. */
		idx = ((ULONG)cover * (pencount - 1) + 127UL) / 255UL;
		if (idx >= pencount)
			idx = pencount - 1;
		SetAPen(rp, pens[idx]);
		WritePixel(rp, x + (LONG)ix, y + (LONG)iy);
		return;
	}

	thr = tte_bayer4[iy & 3][ix & 3];
	if (cover > thr)
		WritePixel(rp, x + (LONG)ix, y + (LONG)iy);
}

///
/// draw_jam1()

VOID draw_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(GfxBase, IGraphics, GraphicsIFace);
    ULONG ix, iy;
    UBYTE *src;
    struct RastPort *rp = re->re_TargetRPort;
    ULONG mode;
    ULONG fgpen;
    BOOL invert;
    UBYTE *pens;
    ULONG pencount;

    src = px->ttp_Data;
    fgpen = GetAPen(rp);
    pens = re->re_LutPens;
    pencount = re->re_LutPenCount;
    mode = GetDrMd(rp);
    invert = (mode & INVERSVID) ? TRUE : FALSE;
    if (invert)
      SetDrMd(rp, mode & ~INVERSVID);

    /* Dither uses current APen; ramp path sets pens inside the helper. */
    SetAPen(rp, fgpen);
    for (iy = 0; iy < px->ttp_Height; iy++)
      {
        for (ix = 0; ix < px->ttp_Width; ix++)
          {
            lut_plot_coverage(ttb, rp, x, y, ix, iy, *src++, pens, pencount,
              invert);
          }
      }

    SetAPen(rp, fgpen);
    if (invert)
      SetDrMd(rp, mode);
  }

///
/// draw_jam2()

VOID draw_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(GfxBase, IGraphics, GraphicsIFace);
    ULONG pen, mode;
    ULONG ix, iy;
    UBYTE *src;
    struct RastPort *rp = re->re_TargetRPort;
    BOOL invert;
    UBYTE *pens;
    ULONG pencount;

    /* Opaque cell: BPen fill, then coverage → FG dither/ramp. */
    pen = GetAPen(rp);
    SetAPen(rp, GetBPen(rp));
    RectFill(rp, x, y, x + px->ttp_Width - 1, y + px->ttp_Height - 1);
    SetAPen(rp, pen);

    src = px->ttp_Data;
    pens = re->re_LutPens;
    pencount = re->re_LutPenCount;
    mode = GetDrMd(rp);
    invert = (mode & INVERSVID) ? TRUE : FALSE;
    if (invert)
      SetDrMd(rp, mode & ~INVERSVID);

    for (iy = 0; iy < px->ttp_Height; iy++)
      {
        for (ix = 0; ix < px->ttp_Width; ix++)
          {
            lut_plot_coverage(ttb, rp, x, y, ix, iy, *src++, pens, pencount,
              invert);
          }
      }

    SetAPen(rp, pen);
    if (invert)
      SetDrMd(rp, mode);
  }

///
/// transp_jam1()

VOID transp_jam1(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    UBYTE *src, *dst, *g, *ag;
    UBYTE pix, alpha = ~re->re_Transparency;
    struct Rgb fg;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;

    /* get RastPort foreground color */

    get_rp_fgcolor(ttb, re, &fg);

    /* compute render buffer size and expand if too small */

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    if (bufsize > re->re_RendBufSize)
      {
        if (!expand_render_buffer(ttb, re, bufsize)) return;
      }

    /* load background from RastPort to render buffer */

    ReadPixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    /* alphablend pixmap using RastPort foreground color */

    src = px->ttp_Data;
    dst = re->re_RenderBuffer;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00) dst += 3;
            else if (pix == 0xFF)
              {
                *dst++ += (((WORD)fg.r - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)fg.g - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)fg.b - (WORD)*dst) * alpha) >> 8;
              }
            else
              {
                struct Rgb f;

                f.r = dst[0] + ((((WORD)fg.r - (WORD)dst[0]) * alpha) >> 8);
                f.g = dst[1] + ((((WORD)fg.g - (WORD)dst[1]) * alpha) >> 8);
                f.b = dst[2] + ((((WORD)fg.b - (WORD)dst[2]) * alpha) >> 8);
                *dst++ = blend (g, ag, *dst, f.r, pix);
                *dst++ = blend (g, ag, *dst, f.g, pix);
                *dst++ = blend (g, ag, *dst, f.b, pix);
              }
          }
      }

    /* write out alphablended output */

    WritePixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
  }

///
/// transp_jam2()

VOID transp_jam2(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    UBYTE *src, *dst, *g, *ag;
    UBYTE pix, alpha = ~re->re_Transparency;
    struct Rgb fg, bg;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;

    /* get RastPort foreground  and background colors */

    get_rp_fgcolor(ttb, re, &fg);
    get_rp_bgcolor(ttb, re, &bg);

    /* compute render buffer size and expand if too small */

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    if (bufsize > re->re_RendBufSize)
      {
        if (!expand_render_buffer(ttb, re, bufsize)) return;
      }

    /* load background from RastPort to render buffer */

    ReadPixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    /* alphablend pixmap using RastPort foreground and background colors */

    src = px->ttp_Data;
    dst = re->re_RenderBuffer;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00)
              {
                *dst++ += (((WORD)bg.r - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)bg.g - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)bg.b - (WORD)*dst) * alpha) >> 8;
              }
            else if (pix == 0xFF)
              {
                *dst++ += (((WORD)fg.r - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)fg.g - (WORD)*dst) * alpha) >> 8;
                *dst++ += (((WORD)fg.b - (WORD)*dst) * alpha) >> 8;
              }
            else
              {
                struct Rgb bg2, fg2;

                bg2.r = dst[0] + ((((WORD)bg.r - (WORD)dst[0]) * alpha) >> 8);
                bg2.g = dst[1] + ((((WORD)bg.g - (WORD)dst[1]) * alpha) >> 8);
                bg2.b = dst[2] + ((((WORD)bg.b - (WORD)dst[2]) * alpha) >> 8);

                fg2.r = dst[0] + ((((WORD)fg.r - (WORD)dst[0]) * alpha) >> 8);
                fg2.g = dst[1] + ((((WORD)fg.g - (WORD)dst[1]) * alpha) >> 8);
                fg2.b = dst[2] + ((((WORD)fg.b - (WORD)dst[2]) * alpha) >> 8);

                *dst++ = blend (g, ag, bg2.r, fg2.r, pix);
                *dst++ = blend (g, ag, bg2.g, fg2.g, pix);
                *dst++ = blend (g, ag, bg2.b, fg2.b, pix);
              }
          }
      }

    /* write out alphablended output */

    WritePixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG), rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
  }

///
/// transp_jam1_xor()

VOID transp_jam1_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    UBYTE *src, *dst, *g, *ag;
    UBYTE pix, alpha = ~re->re_Transparency;
    struct Rgb fg;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;

    /* get RastPort foreground color */

    get_rp_fgcolor(ttb, re, &fg);

    /* compute render buffer size and expand if too small */

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    if (bufsize > re->re_RendBufSize)
      {
        if (!expand_render_buffer(ttb, re, bufsize)) return;
      }

    /* load background from RastPort to render buffer */

    ReadPixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    /* alphablend pixmap using RastPort foreground color */

    src = px->ttp_Data;
    dst = re->re_RenderBuffer;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00) dst += 3;
            else if (pix == 0xFF)
              {
                *dst++ ^= ((WORD)fg.r * alpha) >> 8;
                *dst++ ^= ((WORD)fg.g * alpha) >> 8;
                *dst++ ^= ((WORD)fg.b * alpha) >> 8;
              }
            else
              {
                struct Rgb f;

                f.r = ((WORD)fg.r * alpha) >> 8;
                f.g = ((WORD)fg.g * alpha) >> 8;
                f.b = ((WORD)fg.b * alpha) >> 8;
                *dst++ ^= blend (g, ag, 0, f.r, pix);
                *dst++ ^= blend (g, ag, 0, f.g, pix);
                *dst++ ^= blend (g, ag, 0, f.b, pix);
              }
          }
      }

    /* write out alphablended output */

    WritePixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
  }

///
/// transp_jam2_xor()

VOID transp_jam2_xor(struct TTEngineBase *ttb, struct TT_Pixmap *px, struct RenderEnv *re,
 LONG x, LONG y)
  {
    USELIB(CyberGfxBase, ICyberGfx, CyberGfxIFace);
    ULONG ix, iy;
    ULONG bufsize;
    UBYTE *src, *dst, *g, *ag;
    UBYTE pix, alpha = ~re->re_Transparency;
    struct Rgb fg, bg;
    struct RastPort *rp = re->re_TargetRPort;

    g = re->re_Gamma;
    ag = re->re_AntiGamma;

    /* get RastPort foreground  and background colors */

    get_rp_fgcolor(ttb, re, &fg);
    get_rp_bgcolor(ttb, re, &bg);

    /* compute render buffer size and expand if too small */

    bufsize = px->ttp_Width * px->ttp_Height * sizeof(ULONG);
    if (bufsize > re->re_RendBufSize)
      {
        if (!expand_render_buffer(ttb, re, bufsize)) return;
      }

    /* load background from RastPort to render buffer */

    ReadPixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);

    /* alphablend pixmap using RastPort foreground and background colors */

    src = px->ttp_Data;
    dst = re->re_RenderBuffer;

    for (ix = 0; ix < px->ttp_Width; ix++)
      {
        for (iy = 0; iy < px->ttp_Height; iy++)
          {
            *dst++ = 0x00;
            pix = *src++;

            if (pix == 0x00)
              {
                *dst++ ^= ((WORD)bg.r * alpha) >> 8;
                *dst++ ^= ((WORD)bg.g * alpha) >> 8;
                *dst++ ^= ((WORD)bg.b * alpha) >> 8;
              }
            else if (pix == 0xFF)
              {
                *dst++ ^= ((WORD)fg.r * alpha) >> 8;
                *dst++ ^= ((WORD)fg.g * alpha) >> 8;
                *dst++ ^= ((WORD)fg.b * alpha) >> 8;
              }
            else
              {
                struct Rgb bg2, fg2;

                bg2.r = ((WORD)bg.r * alpha) >> 8;
                bg2.g = ((WORD)bg.g * alpha) >> 8;
                bg2.b = ((WORD)bg.b * alpha) >> 8;

                fg2.r = ((WORD)fg.r * alpha) >> 8;
                fg2.g = ((WORD)fg.g * alpha) >> 8;
                fg2.b = ((WORD)fg.b * alpha) >> 8;

                *dst++ ^= blend (g, ag, bg2.r, fg2.r, pix);
                *dst++ ^= blend (g, ag, bg2.g, fg2.g, pix);
                *dst++ ^= blend (g, ag, bg2.b, fg2.b, pix);
              }
          }
      }

    /* write out alphablended output */

    WritePixelArray(re->re_RenderBuffer, 0, 0, px->ttp_Width * sizeof(ULONG),
     rp, x, y, px->ttp_Width, px->ttp_Height, RECTFMT_ARGB);
  }

///

