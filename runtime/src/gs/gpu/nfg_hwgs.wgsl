// NFG-HWGS: Standalone Hardware PS2 GS Vertex & Fragment Rasterizer Shader (WebGPU WGSL)
// Designed around Shadow Hearts (SH1 / Covenant / FTNW) GS workload traits:
//   - Direct PS2 VRAM & CLUT sampling (eliminates per-palette texture churn)
//   - High-bit CT24 + T8H/T4HL/T4HH texture unpacking
//   - 2-Pass AFAIL=RGB_ONLY emulation (pass_mode 1 = opaque depth write, 2 = translucent color only)

struct HwgsParams {
    vp_scale    : vec4<f32>,  // x = inv_half_w * 2, y = inv_half_h * 2, z = scale, w = fix_alpha
    cfg0        : vec4<u32>,  // x = pass_mode (0=single, 1=rgb_only_p1, 2=rgb_only_p2), y = atst, z = aref, w = tfx
    cfg1        : vec4<u32>,  // x = tme, y = fge, z = fog_rgb, w = clut_slot
    tex0        : vec4<u32>,  // x = tbp_words, y = tbw, z = tpsm, w = (tw & 0xFFFF) | (th << 16)
};

@group(0) @binding(0) var<storage, read> vram : array<u32>;
@group(0) @binding(1) var<storage, read> clut : array<u32>;
@group(0) @binding(2) var<uniform> params : HwgsParams;

struct VsIn {
    @location(0) pos_z : vec3<f32>,
    @location(1) stq   : vec3<f32>,
    @location(2) color : vec4<f32>,
    @location(3) fog   : f32,
};

struct VsOut {
    @builtin(position) pos : vec4<f32>,
    @location(0) stq       : vec3<f32>,
    @location(1) color     : vec4<f32>,
    @location(2) fog       : f32,
};

@vertex
fn vs_main(in : VsIn) -> VsOut {
    var out : VsOut;
    let ndc_x = in.pos_z.x * params.vp_scale.x - 1.0;
    let ndc_y = 1.0 - in.pos_z.y * params.vp_scale.y;
    let ndc_z = clamp(in.pos_z.z, 0.0, 1.0);
    out.pos = vec4<f32>(ndc_x, ndc_y, ndc_z, 1.0);
    out.stq = in.stq;
    out.color = in.color;
    out.fog = in.fog;
    return out;
}

fn unpack_rgba8(word : u32) -> vec4<f32> {
    return vec4<f32>(
        f32(word & 0xFFu) / 255.0,
        f32((word >> 8u) & 0xFFu) / 255.0,
        f32((word >> 16u) & 0xFFu) / 255.0,
        f32((word >> 24u) & 0xFFu) / 128.0
    );
}

fn read_vram_word(x : u32, y : u32) -> u32 {
    let tbw_px = max(params.tex0.y, 1u) * 64u;
    let addr = params.tex0.x + y * tbw_px + x;
    let total = arrayLength(&vram);
    if (total == 0u) {
        return 0u;
    }
    return vram[addr % total];
}

fn sample_gs_texel(u_px : u32, v_px : u32) -> vec4<f32> {
    let tw = 1u << min(params.tex0.w & 0xFu, 10u);
    let th = 1u << min((params.tex0.w >> 16u) & 0xFu, 10u);
    let tx = u_px % max(tw, 1u);
    let ty = v_px % max(th, 1u);
    let psm = params.tex0.z;
    let w = read_vram_word(tx, ty);
    let clut_total = arrayLength(&clut);

    // PSMT8H (0x1B): high 8 bits of CT32 hold CLUT index
    if (psm == 0x1Bu && clut_total > 0u) {
        let idx = ((w >> 24u) & 0xFFu) + (params.cfg1.w << 8u);
        return unpack_rgba8(clut[idx % clut_total]);
    }
    // PSMT4HL (0x24) / PSMT4HH (0x2C): 4-bit nibbles in high byte
    if ((psm == 0x24u || psm == 0x2Cu) && clut_total > 0u) {
        let shift = select(28u, 24u, psm == 0x24u);
        let idx = ((w >> shift) & 0xFu) + (params.cfg1.w << 8u);
        return unpack_rgba8(clut[idx % clut_total]);
    }
    // PSMT8 (0x13) / PSMT4 (0x14): low index lookup in CLUT
    if ((psm == 0x13u || psm == 0x14u) && clut_total > 0u) {
        let mask = select(0xFFu, 0xFu, psm == 0x14u);
        let idx = (w & mask) + (params.cfg1.w << 8u);
        return unpack_rgba8(clut[idx % clut_total]);
    }
    // PSMCT24 (0x01): force alpha 1.0 (0x80)
    if (psm == 0x01u) {
        return vec4<f32>(
            f32(w & 0xFFu) / 255.0,
            f32((w >> 8u) & 0xFFu) / 255.0,
            f32((w >> 16u) & 0xFFu) / 255.0,
            1.0
        );
    }
    return unpack_rgba8(w);
}

fn eval_alpha_test(alpha_byte : u32) -> bool {
    let atst = params.cfg0.y;
    let aref = params.cfg0.z;
    if (atst == 0u) { return false; }      // NEVER
    if (atst == 1u) { return true; }       // ALWAYS
    if (atst == 2u) { return alpha_byte < aref; }
    if (atst == 3u) { return alpha_byte <= aref; }
    if (atst == 4u) { return alpha_byte == aref; }
    if (atst == 5u) { return alpha_byte >= aref; }
    if (atst == 6u) { return alpha_byte > aref; }
    return alpha_byte != aref;             // NOTEQUAL
}

@fragment
fn fs_main(in : VsOut) -> @location(0) vec4<f32> {
    var col = in.color;
    if (params.cfg1.x != 0u) {
        let inv_q = 1.0 / max(in.stq.z, 1e-6);
        let u = in.stq.x * inv_q * f32(1u << min(params.tex0.w & 0xFu, 10u));
        let v = in.stq.y * inv_q * f32(1u << min((params.tex0.w >> 16u) & 0xFu, 10u));
        let tex = sample_gs_texel(u32(max(u, 0.0)), u32(max(v, 0.0)));
        if (params.cfg0.w == 0u) {
            // TFX = MODULATE (double GS brightness semantics clamped)
            col = vec4<f32>(min(tex.rgb * in.color.rgb * 2.0, vec3<f32>(1.0)), min(tex.a * in.color.a * 2.0, 2.0));
        } else if (params.cfg0.w == 1u) {
            // TFX = DECAL
            col = tex;
        } else {
            // TFX = HIGHLIGHT
            col = vec4<f32>(min(tex.rgb * in.color.rgb * 2.0 + in.color.aaa, vec3<f32>(1.0)), min(tex.a + in.color.a, 2.0));
        }
    }

    let alpha_u8 = u32(clamp(round(col.a * 128.0), 0.0, 255.0));
    let apass = eval_alpha_test(alpha_u8);
    if (params.cfg0.x == 0u || params.cfg0.x == 1u) {
        if (!apass) { discard; }
    } else if (params.cfg0.x == 2u) {
        if (apass) { discard; }
    }

    if (params.cfg1.y != 0u) {
        let fog_col = vec3<f32>(
            f32(params.cfg1.z & 0xFFu) / 255.0,
            f32((params.cfg1.z >> 8u) & 0xFFu) / 255.0,
            f32((params.cfg1.z >> 16u) & 0xFFu) / 255.0
        );
        let f = clamp(in.fog, 0.0, 1.0);
        col = vec4<f32>(mix(fog_col, col.rgb, f), col.a);
    }

    return vec4<f32>(clamp(col.rgb, vec3<f32>(0.0), vec3<f32>(1.0)), clamp(col.a, 0.0, 1.0));
}
