// Replays the X-Unit blitter list at native output resolution with sub-pixel positions.
#include "Common.hlsli"
struct Sprite { float2 pos, size; uint at; int pitch; uint pal, cmd; int hd; float2 uvSize; float uvX; float2 src; float2 clip; };   // SpriteInstance in SceneBuilder.hpp
ByteAddressBuffer        g_gfx     : register(t0);   // unpacked pictures, one byte per pixel (SpriteStore.hpp)
StructuredBuffer<Sprite> g_sprites : register(t1);
StructuredBuffer<uint>   g_palette : register(t2);   // xRGB1555 per entry
ByteAddressBuffer        g_layer   : register(t3);   // 512x256 uint32: pen | 0x10000 below | 0x20000 above; columns 510 and 511: pen of the row under sprites and outside the playfield
Texture2D                g_hd[]    : register(t0, space1);
SamplerState g_linear : register(s0);

struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; float y : TEXCOORD1; nointerpolation uint id : SPRITE; };

float3 Pen(uint i) { uint c = g_palette[i & 0x7fff]; return float3((c >> 10) & 31, (c >> 5) & 31, c & 31) / 31.0; }

[RootSignature(ROOTSIG)]
VSOut VSSprite(uint v : SV_VertexID, uint id : SV_InstanceID)
{
	Sprite s = g_sprites[id];
	float2 c = float2(v & 1, v >> 1);
	float2 q = c * s.size, p = s.pos + q;
	VSOut o;
	o.pos = float4(p.x * g_proj.x + g_proj.y, p.y * g_proj.z + g_proj.w, 0, 1);
	o.uv = float2((s.cmd & 0x10) ? 1 - c.x : c.x, (s.cmd & 0x20) ? 1 - c.y : c.y) * s.src;   // in pixels of the picture
	o.y = p.y;
	o.id = id;
	return o;
}

// One texel, premultiplied alpha, following the blitter's zero/non-zero rules.
float4 Texel(Sprite s, int2 t)
{
	// Clamp instead of fading out: large objects are assembled from abutting blits and must not show seams.
	t = clamp(t, 0, int2(s.src) - 1);
	uint op = s.cmd & 15, col = (s.cmd >> 16) & 255, p = 1;
	if (op != 12) { uint a = s.at + uint(t.y * s.pitch + t.x); p = (g_gfx.Load(a & ~3u) >> ((a & 3) * 8)) & 255; }
	uint pen;
	if (op == 12)      pen = s.pal | col;
	else if (p == 0) { if (op & 4) pen = s.pal | col; else if (op & 1) pen = s.pal; else return 0; }
	else             { if (op & 8) pen = s.pal | col; else if (op & 2) pen = s.pal | p; else return 0; }
	return float4(Pen(pen), 1);
}
float4 Filtered(Sprite s, float2 uv)
{
	if (g_filter == 0) return Texel(s, int2(floor(uv)));
	float2 px = max(fwidth(uv), 1e-4), t = uv - 0.5; int2 b = int2(floor(t)); float2 f = t - b;
	if (g_filter == 1) {                                   // crisp pixels with one-output-pixel smooth edges
		f = saturate((f - 0.5) / min(px, 1.0) + 0.5);
		return lerp(lerp(Texel(s, b), Texel(s, b + int2(1, 0)), f.x), lerp(Texel(s, b + int2(0, 1)), Texel(s, b + 1), f.x), f.y);
	}
	// Bicubic (Mitchell-like, B=0.2 C=0.4): smooths digitised-photo dither without ringing.
	float2 w0, w1, w2, w3, f2 = f * f, f3 = f2 * f; const float B = 0.2, C = 0.4;
	w0 = (-(B + 6 * C) * f3 + (3 * B + 12 * C) * f2 - (3 * B + 6 * C) * f + B) / 6;
	w1 = ((12 - 9 * B - 6 * C) * f3 + (-18 + 12 * B + 6 * C) * f2 + (6 - 2 * B)) / 6;
	w3 = ((B + 6 * C) * f3 - 6 * C * f2) / 6; w2 = 1 - w0 - w1 - w3;
	float wx[4] = { w0.x, w1.x, w2.x, w3.x }, wy[4] = { w0.y, w1.y, w2.y, w3.y }; float4 sum = 0;
	[unroll] for (int y = 0; y < 4; y++) [unroll] for (int x = 0; x < 4; x++) sum += Texel(s, b + int2(x - 1, y - 1)) * wx[x] * wy[y];
	sum.a = saturate(sum.a); sum.rgb = clamp(sum.rgb, 0, sum.a);
	// tighten the alpha edge so silhouettes stay crisp at 4K
	float a = smoothstep(0.25, 0.75, sum.a); return sum.a > 0 ? float4(sum.rgb / sum.a * a, a) : 0;
}
[RootSignature(ROOTSIG)]
float4 PSSprite(VSOut i) : SV_Target
{
	Sprite s = g_sprites[i.id];
	if (i.y < s.clip.x || i.y >= s.clip.y + 1) discard;        // the blitter's own clip window
	if (s.hd >= 0) { float2 uv = (i.uv + float2(s.uvX, 0)) / s.uvSize; if (any(uv < 0) || any(uv > 1)) discard; float4 c = g_hd[NonUniformResourceIndex(s.hd)].Sample(g_linear, uv); return float4(c.rgb * c.a, c.a); }
	float4 c = Filtered(s, i.uv); if (c.a <= 0) discard;
	return c;
}

// CPU-drawn pixels (text, status panels, erased background) that the blitter list does not contain.
struct FSOut { float4 pos : SV_Position; float2 game : TEXCOORD0; };
[RootSignature(ROOTSIG)]
FSOut VSLayer(uint v : SV_VertexID)
{
	float2 c = float2((v << 1) & 2, v & 2); FSOut o; o.pos = float4(c * float2(2, -2) + float2(-1, 1), 0, 1);
	o.game = float2((o.pos.x - g_proj.y) / g_proj.x, (o.pos.y - g_proj.w) / g_proj.z); return o;
}
float4 LayerTexel(int2 t, uint bit)
{
	if (t.y < 0 || t.y >= 254) return 0; int m = int(g_margin);
	// Status panels move to the edges of a wide picture: player 1 left, player 3 right, player 2 stays in the middle.
	if ((g_flags & F_HUDEDGE) && t.y < 23) { if (t.x < 134 - m) t.x += m; else if (t.x >= 267 + m) t.x -= m; else if (t.x < 134 || t.x >= 267) return 0; if (t.x < 0 || t.x >= 400) return 0; }
	if ((g_flags & F_COCKPIT) && t.y >= 32 && t.y < 54)
	{	// corners go to the edges of the screen, the straight part between them repeats (its rivets are 24.5 pixels apart)
		bool r = t.x >= 200; int x = r ? 399 - t.x : t.x; if (x < 64 - m) x += m; else if (x < 64) x = 64 + (x - 64 + 490) % 49; t.x = r ? 399 - x : x;
	}
	if (t.x < 0 || t.x >= 400) { if (m == 0) return 0; t.x = 511; }                      // sky and ground run on
	uint v = g_layer.Load(uint(t.y * 512 + t.x) * 4);
	if (v == 0) v = g_layer.Load(uint(t.y * 512 + 510) * 4);                            // under a sprite that has been moved: colour of the row
	return (v & bit) ? float4(Pen(v), 1) : 0;
}float4 Layer(float2 g, uint bit)
{
	if (g_filter == 0) return LayerTexel(int2(floor(g)), bit);
	float2 px = max(fwidth(g), 1e-4), t = g - 0.5; int2 b = int2(floor(t)); float2 f = saturate((t - b - 0.5) / min(px * (g_filter == 2 ? 2.5 : 1.0), 1.0) + 0.5);
	return lerp(lerp(LayerTexel(b, bit), LayerTexel(b + int2(1, 0), bit), f.x), lerp(LayerTexel(b + int2(0, 1), bit), LayerTexel(b + 1, bit), f.x), f.y);
}
[RootSignature(ROOTSIG)] float4 PSLayerBelow(FSOut i) : SV_Target { return Layer(i.game, 0x10000); }
[RootSignature(ROOTSIG)] float4 PSLayerAbove(FSOut i) : SV_Target { return Layer(i.game, 0x20000); }
