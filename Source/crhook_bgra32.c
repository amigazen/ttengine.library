/* Cliprect hooks for 32-bit RGB framebuffer formats.
 *
 * Soft pixels use the 32-level blend LUT. Opaque 0 / 0xFF stay as solid
 * pen writes. Byte lanes are assembled into one ULONG store (no bfins).
 */

#include <exec/types.h>
#include <graphics/rastport.h>
#include <proto/cybergraphics.h>
#include <proto/graphics.h>
#include <cybergraphx/cybergraphics.h>

#include "lib.h"
#include "lib_blend.h"

/* Pack display RGB into a 32-bit pixel. Channel order matches PIXFMT_*. */
#define PACK_BGRA(r, g, b)  (((ULONG)(b) << 24) | ((ULONG)(g) << 16) | ((ULONG)(r) << 8))
#define PACK_ARGB(r, g, b)  (((ULONG)(r) << 16) | ((ULONG)(g) << 8)  | ((ULONG)(b)))
#define PACK_RGBA(r, g, b)  (((ULONG)(r) << 24) | ((ULONG)(g) << 16) | ((ULONG)(b) << 8))

#define UNPACK_BGRA_R(u)  ((UBYTE)(((u) >> 8) & 0xFF))
#define UNPACK_BGRA_G(u)  ((UBYTE)(((u) >> 16) & 0xFF))
#define UNPACK_BGRA_B(u)  ((UBYTE)(((u) >> 24) & 0xFF))

#define UNPACK_ARGB_R(u)  ((UBYTE)(((u) >> 16) & 0xFF))
#define UNPACK_ARGB_G(u)  ((UBYTE)(((u) >> 8) & 0xFF))
#define UNPACK_ARGB_B(u)  ((UBYTE)((u) & 0xFF))

#define UNPACK_RGBA_R(u)  ((UBYTE)(((u) >> 24) & 0xFF))
#define UNPACK_RGBA_G(u)  ((UBYTE)(((u) >> 16) & 0xFF))
#define UNPACK_RGBA_B(u)  ((UBYTE)(((u) >> 8) & 0xFF))

enum {
	FMT_BGRA = 0,
	FMT_ARGB = 1,
	FMT_RGBA = 2
};

static ULONG pack_rgb(int fmt, UBYTE r, UBYTE g, UBYTE b)
{
	if (fmt == FMT_ARGB)
		return PACK_ARGB(r, g, b);
	if (fmt == FMT_RGBA)
		return PACK_RGBA(r, g, b);
	return PACK_BGRA(r, g, b);
}

static void unpack_rgb(int fmt, ULONG u, UBYTE *r, UBYTE *g, UBYTE *b)
{
	if (fmt == FMT_ARGB) {
		*r = UNPACK_ARGB_R(u);
		*g = UNPACK_ARGB_G(u);
		*b = UNPACK_ARGB_B(u);
	} else if (fmt == FMT_RGBA) {
		*r = UNPACK_RGBA_R(u);
		*g = UNPACK_RGBA_G(u);
		*b = UNPACK_RGBA_B(u);
	} else {
		*r = UNPACK_BGRA_R(u);
		*g = UNPACK_BGRA_G(u);
		*b = UNPACK_BGRA_B(u);
	}
}

static ULONG soft_over_bg(struct TTEBlendTable *bt, const UBYTE *lv,
	UBYTE cov, UBYTE bg_r, UBYTE bg_g, UBYTE bg_b, int fmt)
{
	UBYTE lev;

	lev = lv[cov];
	return pack_rgb(fmt, bt->t[0][lev][bg_r], bt->t[1][lev][bg_g], bt->t[2][lev][bg_b]);
}

static void dirblit_rgb32(struct DirBlitData *dbd, int fmt)
{
	LONG row, col, w, h;
	ULONG lmod;
	ULONG *dstptr;
	UBYTE *srcptr;
	UBYTE *gamma;
	UBYTE *antigamma;
	UBYTE alpha;
	struct Rgb bg, fg;
	ULONG bgdirect, fgdirect;
	struct TTEBlendTable *bt;
	const UBYTE *lv;
	struct Library *GfxBase;

	GfxBase = dbd->ttb->ttb_GfxBase;
	lmod = dbd->bitmap_mod >> 2;
	dstptr = (ULONG *)dbd->bitmap_base + dbd->bounds.MinY * lmod;
	srcptr = dbd->px->ttp_Data + dbd->srcy * dbd->px->ttp_Width;
	w = dbd->bounds.MaxX - dbd->bounds.MinX + 1;
	h = dbd->bounds.MaxY - dbd->bounds.MinY + 1;
	gamma = dbd->re->re_Gamma;
	antigamma = dbd->re->re_AntiGamma;
	alpha = dbd->re->re_Transparency;
	lv = dbd->ttb->ttb_BlendLevel;

	/* Wake some CGX drivers before direct memory access. */
	ReadPixel(dbd->re->re_TargetRPort, 0, 0);

	get_rp_fgcolor(dbd->ttb, dbd->re, &fg);
	bt = blend_table_for(dbd->ttb, dbd->re, &fg);
	fgdirect = pack_rgb(fmt, fg.r, fg.g, fg.b);

	if (dbd->background)
	{
		get_rp_bgcolor(dbd->ttb, dbd->re, &bg);
		bgdirect = pack_rgb(fmt, bg.r, bg.g, bg.b);

		if (dbd->re->re_Transparency == 0)
		{
			/* JAM2, opaque: no framebuffer read for solid pens. */
			for (row = 0; row < h; row++)
			{
				for (col = 0; col < w; col++)
				{
					UBYTE b;
					ULONG *dst;

					b = srcptr[col + dbd->srcx];
					dst = &dstptr[col + dbd->bounds.MinX];

					if (b == 0) {
						if (dbd->xor)
							*dst ^= bgdirect;
						else
							*dst = bgdirect;
					} else if (b == 0xFF) {
						if (dbd->xor)
							*dst ^= fgdirect;
						else
							*dst = fgdirect;
					} else if (bt != NULL) {
						ULONG p;

						p = soft_over_bg(bt, lv, b, bg.r, bg.g, bg.b, fmt);
						if (dbd->xor)
							*dst ^= p;
						else
							*dst = p;
					} else {
						ULONG p;

						p = pack_rgb(fmt,
							blend(gamma, antigamma, bg.r, fg.r, b),
							blend(gamma, antigamma, bg.g, fg.g, b),
							blend(gamma, antigamma, bg.b, fg.b, b));
						if (dbd->xor)
							*dst ^= p;
						else
							*dst = p;
					}
				}
				dstptr += lmod;
				srcptr += dbd->px->ttp_Width;
			}
		}
		else
		{
			/* JAM2 + transparency: still need the destination pixel. */
			for (row = 0; row < h; row++)
			{
				for (col = 0; col < w; col++)
				{
					UBYTE b;
					ULONG u;
					ULONG *dst;
					struct Rgb s, t;

					b = srcptr[col + dbd->srcx];
					dst = &dstptr[col + dbd->bounds.MinX];
					u = *dst;
					unpack_rgb(fmt, u, &s.r, &s.g, &s.b);

					if (b == 0x00) {
						s.b = (UBYTE)(s.b + ((((WORD)bg.b - (WORD)s.b) * alpha) >> 8));
						s.g = (UBYTE)(s.g + ((((WORD)bg.g - (WORD)s.g) * alpha) >> 8));
						s.r = (UBYTE)(s.r + ((((WORD)bg.r - (WORD)s.r) * alpha) >> 8));
						if (dbd->xor)
							*dst ^= pack_rgb(fmt, s.r, s.g, s.b);
						else
							*dst = pack_rgb(fmt, s.r, s.g, s.b);
					} else if (b == 0xFF) {
						s.b = (UBYTE)(s.b + ((((WORD)fg.b - (WORD)s.b) * alpha) >> 8));
						s.g = (UBYTE)(s.g + ((((WORD)fg.g - (WORD)s.g) * alpha) >> 8));
						s.r = (UBYTE)(s.r + ((((WORD)fg.r - (WORD)s.r) * alpha) >> 8));
						if (dbd->xor)
							*dst ^= pack_rgb(fmt, s.r, s.g, s.b);
						else
							*dst = pack_rgb(fmt, s.r, s.g, s.b);
					} else {
						unpack_rgb(fmt, u, &t.r, &t.g, &t.b);
						s.b = (UBYTE)(t.b + ((((WORD)bg.b - (WORD)t.b) * alpha) >> 8));
						s.g = (UBYTE)(t.g + ((((WORD)bg.g - (WORD)t.g) * alpha) >> 8));
						s.r = (UBYTE)(t.r + ((((WORD)bg.r - (WORD)t.r) * alpha) >> 8));
						t.b = (UBYTE)(t.b + ((((WORD)fg.b - (WORD)t.b) * alpha) >> 8));
						t.g = (UBYTE)(t.g + ((((WORD)fg.g - (WORD)t.g) * alpha) >> 8));
						t.r = (UBYTE)(t.r + ((((WORD)fg.r - (WORD)t.r) * alpha) >> 8));
						if (dbd->xor)
							*dst ^= pack_rgb(fmt,
								blend(gamma, antigamma, s.r, t.r, b),
								blend(gamma, antigamma, s.g, t.g, b),
								blend(gamma, antigamma, s.b, t.b, b));
						else
							*dst = pack_rgb(fmt,
								blend(gamma, antigamma, s.r, t.r, b),
								blend(gamma, antigamma, s.g, t.g, b),
								blend(gamma, antigamma, s.b, t.b, b));
					}
				}
				dstptr += lmod;
				srcptr += dbd->px->ttp_Width;
			}
		}
	}
	else
	{
		/* JAM1 */
		if (dbd->re->re_Transparency == 0)
		{
			for (row = 0; row < h; row++)
			{
				for (col = 0; col < w; col++)
				{
					UBYTE b;
					ULONG *dst;

					b = srcptr[col + dbd->srcx];
					if (b == 0)
						continue;
					dst = &dstptr[col + dbd->bounds.MinX];
					if (b == 0xFF) {
						if (dbd->xor)
							*dst ^= fgdirect;
						else
							*dst = fgdirect;
					} else if (bt != NULL) {
						UBYTE br, bgc, bb;
						UBYTE lev;
						ULONG u;

						u = *dst;
						unpack_rgb(fmt, u, &br, &bgc, &bb);
						lev = lv[b];
						if (dbd->xor)
							*dst ^= pack_rgb(fmt, bt->t[0][lev][br],
								bt->t[1][lev][bgc], bt->t[2][lev][bb]);
						else
							*dst = pack_rgb(fmt, bt->t[0][lev][br],
								bt->t[1][lev][bgc], bt->t[2][lev][bb]);
					} else {
						UBYTE br, bgc, bb;
						ULONG u;

						u = *dst;
						unpack_rgb(fmt, u, &br, &bgc, &bb);
						if (dbd->xor)
							*dst ^= pack_rgb(fmt,
								blend(gamma, antigamma, br, fg.r, b),
								blend(gamma, antigamma, bgc, fg.g, b),
								blend(gamma, antigamma, bb, fg.b, b));
						else
							*dst = pack_rgb(fmt,
								blend(gamma, antigamma, br, fg.r, b),
								blend(gamma, antigamma, bgc, fg.g, b),
								blend(gamma, antigamma, bb, fg.b, b));
					}
				}
				dstptr += lmod;
				srcptr += dbd->px->ttp_Width;
			}
		}
		else
		{
			for (row = 0; row < h; row++)
			{
				for (col = 0; col < w; col++)
				{
					UBYTE b;
					ULONG u;
					ULONG *dst;
					struct Rgb s;

					b = srcptr[col + dbd->srcx];
					if (b == 0)
						continue;
					dst = &dstptr[col + dbd->bounds.MinX];
					u = *dst;
					unpack_rgb(fmt, u, &s.r, &s.g, &s.b);
					if (b == 0xFF) {
						s.b = (UBYTE)(s.b + ((((WORD)fg.b - (WORD)s.b) * alpha) >> 8));
						s.g = (UBYTE)(s.g + ((((WORD)fg.g - (WORD)s.g) * alpha) >> 8));
						s.r = (UBYTE)(s.r + ((((WORD)fg.r - (WORD)s.r) * alpha) >> 8));
						if (dbd->xor)
							*dst ^= pack_rgb(fmt, s.r, s.g, s.b);
						else
							*dst = pack_rgb(fmt, s.r, s.g, s.b);
					} else {
						struct Rgb t;

						t.b = (UBYTE)(s.b + ((((WORD)fg.b - (WORD)s.b) * alpha) >> 8));
						t.g = (UBYTE)(s.g + ((((WORD)fg.g - (WORD)s.g) * alpha) >> 8));
						t.r = (UBYTE)(s.r + ((((WORD)fg.r - (WORD)s.r) * alpha) >> 8));
						if (dbd->xor)
							*dst ^= pack_rgb(fmt,
								blend(gamma, antigamma, s.r, t.r, b),
								blend(gamma, antigamma, s.g, t.g, b),
								blend(gamma, antigamma, s.b, t.b, b));
						else
							*dst = pack_rgb(fmt,
								blend(gamma, antigamma, s.r, t.r, b),
								blend(gamma, antigamma, s.g, t.g, b),
								blend(gamma, antigamma, s.b, t.b, b));
					}
				}
				dstptr += lmod;
				srcptr += dbd->px->ttp_Width;
			}
		}
	}
}

void dirblit_bgra32(struct DirBlitData *dbd)
{
	dirblit_rgb32(dbd, FMT_BGRA);
}

void dirblit_argb32(struct DirBlitData *dbd)
{
	dirblit_rgb32(dbd, FMT_ARGB);
}

void dirblit_rgba32(struct DirBlitData *dbd)
{
	dirblit_rgb32(dbd, FMT_RGBA);
}
