/* lib_blend.h */

UBYTE blend(UBYTE *g, UBYTE *ag, UBYTE bg, UBYTE fg, UBYTE a);
void get_rp_bgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest);
void get_rp_fgcolor(struct TTEngineBase *ttb, struct RenderEnv *re, struct Rgb *dest);
struct TTEBlendTable *blend_table_for(struct TTEngineBase *ttb, struct RenderEnv *re,
	const struct Rgb *fg);
APTR lease_render_buffer(struct TTEngineBase *ttb, ULONG need, ULONG *got);
void release_render_buffer(struct TTEngineBase *ttb, APTR buf);
