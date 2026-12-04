// NFG-HWGS: Standalone Hardware PS2 GS Vertex & Fragment Rasterizer Shader (WebGPU WGSL)
// Fact-checked against .knowledge/ps2/ps2sdk/common/include/gs_psm.h & gs_gp.h:
//   - GS swizzled VRAM lookup via shared g_tables + SCALE*SCALE stride
//   - FST=1 (10.4 UV / 16.0 texel coords) & FST=0 (perspective ST/Q * (tw, th))
//   - CT32, CT24, CT16, CT16S, T8, T4, T8H (bits 24..31), T4HL (bits 24..27), T4HH (bits 28..31)
//   - TCC (0=RGB uses vertex alpha, 1=RGBA uses modulated texture alpha)
//   - WMS/WMT clamp & repeat wrapping, optional 2x2 bilinear filter, 2-pass AFAIL=RGB_ONLY

struct HwgsParams {
    vp_scale : vec4<f32>,  // x = 2*scale/target_w_px, y = 2*scale/target_h_px, z = f32(scale_sq), w = fix_alpha
    cfg0     : vec4<u32>,  // x = pass_mode (0=single, 1=rgb_only_p1, 2=rgb_only_p2, 3=color_only), y = atst, z = aref, w = flags0
    cfg1     : vec4<u32>,  // x = tfx, y = fge, z = fog_rgb, w = clut_slot
    tex0     : vec4<u32>,  // x = tbp_words, y = tbw, z = tpsm, w = (tw & 0xFFFF) | (th << 16)
    clamp0   : vec4<u32>,  // x = wms, y = wmt, z = minu|(maxu<<16), w = minv|(maxv<<16)
};

@group(0) @binding(0) var<storage, read> vram   : array<u32>;
@group(0) @binding(1) var<storage, read> clut   : array<u32>;
@group(0) @binding(2) var<uniform> params       : HwgsParams;
@group(0) @binding(3) var<storage, read> tables : array<u32>;

const T_OFF32  : u32 = 0u;
const T_OFFZ32 : u32 = 2048u;
const T_OFF16  : u32 = 4096u;
const T_OFF16S : u32 = 8192u;
const T_OFF8   : u32 = 20480u;
const T_OFF4   : u32 = 28672u;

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
    let half_px = 0.5 / sqrt(max(params.vp_scale.z, 1.0));
    let ndc_x = (in.pos_z.x + half_px) * params.vp_scale.x - 1.0;
    let ndc_y = 1.0 - (in.pos_z.y + half_px) * params.vp_scale.y;
    let ndc_z = clamp(in.pos_z.z, 0.0, 1.0);
    out.pos = vec4<f32>(ndc_x, ndc_y, ndc_z, 1.0);
    out.stq = in.stq;
    out.color = in.color;
    out.fog = in.fog;
    return out;
}

struct Loc {
    word  : u32,
    shift : u32,
    mask  : u32,
};

fn page_addr(bp : u32, bw : u32, x : u32, y : u32, pw : u32, ph : u32) -> u32 {
    let per_row = max(1u, (bw * 64u) / pw);
    return bp * 256u + ((x / pw) + (y / ph) * per_row) * 8192u;
}

fn locate(psm : u32, bp : u32, bw : u32, x : u32, y : u32) -> Loc {
    var a = 0u;
    var shift = 0u;
    var mask = 0xFFFFFFFFu;
    switch psm {
        case 0x30u {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFFZ32 + (y & 31u) * 64u + (x & 63u)];
        }
        case 0x31u {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFFZ32 + (y & 31u) * 64u + (x & 63u)];
            mask = 0xFFFFFFu;
        }
        case 0x01u {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFF32 + (y & 31u) * 64u + (x & 63u)];
            mask = 0xFFFFFFu;
        }
        case 0x02u {
            a = page_addr(bp, bw, x, y, 64u, 64u) + tables[T_OFF16 + (y & 63u) * 64u + (x & 63u)];
            shift = (a & 2u) * 8u;
            mask = 0xFFFFu;
        }
        case 0x0Au {
            a = page_addr(bp, bw, x, y, 64u, 64u) + tables[T_OFF16S + (y & 63u) * 64u + (x & 63u)];
            shift = (a & 2u) * 8u;
            mask = 0xFFFFu;
        }
        case 0x13u {
            a = page_addr(bp, bw, x, y, 128u, 64u) + tables[T_OFF8 + (y & 63u) * 128u + (x & 127u)];
            shift = (a & 3u) * 8u;
            mask = 0xFFu;
        }
        case 0x14u {
            let n = tables[T_OFF4 + (y & 127u) * 128u + (x & 127u)];
            a = page_addr(bp, bw, x, y, 128u, 128u) + (n >> 1u);
            shift = (a & 3u) * 8u + (n & 1u) * 4u;
            mask = 0xFu;
        }
        case 0x1Bu {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFF32 + (y & 31u) * 64u + (x & 63u)];
            shift = 24u;
            mask = 0xFFu;
        }
        case 0x24u {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFF32 + (y & 31u) * 64u + (x & 63u)];
            shift = 24u;
            mask = 0xFu;
        }
        case 0x2Cu {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFF32 + (y & 31u) * 64u + (x & 63u)];
            shift = 28u;
            mask = 0xFu;
        }
        default {
            a = page_addr(bp, bw, x, y, 64u, 32u) + tables[T_OFF32 + (y & 31u) * 64u + (x & 63u)];
        }
    }
    return Loc((a & 0x3FFFFFu) >> 2u, shift, mask);
}

fn unpack_rgba8(word : u32) -> vec4<f32> {
    return vec4<f32>(
        f32(word & 0xFFu) / 255.0,
        f32((word >> 8u) & 0xFFu) / 255.0,
        f32((word >> 16u) & 0xFFu) / 255.0,
        f32((word >> 24u) & 0xFFu) / 128.0
    );
}

fn unpack_rgba16(raw : u32) -> vec4<f32> {
    let r = f32((raw & 0x1Fu) << 3u) / 255.0;
    let g = f32(((raw >> 5u) & 0x1Fu) << 3u) / 255.0;
    let b = f32(((raw >> 10u) & 0x1Fu) << 3u) / 255.0;
    var a_u = (params.cfg0.z >> 8u) & 0xFFu;
    if ((raw & 0x8000u) != 0u) {
        a_u = (params.cfg0.z >> 16u) & 0xFFu;
    } else if (((params.cfg0.z >> 24u) & 1u) != 0u && (raw & 0x7FFFu) == 0u) {
        a_u = 0u;
    }
    let a = f32(a_u) / 128.0;
    return vec4<f32>(r, g, b, a);
}

fn wrap_coord(coord : i32, wm : u32, size : u32, min_c : u32, max_c : u32) -> u32 {
    let sz = max(i32(size), 1);
    if (wm == 0u) {
        // REPEAT
        return u32(((coord % sz) + sz) % sz);
    }
    if (wm == 1u) {
        // CLAMP
        return u32(clamp(coord, 0, sz - 1));
    }
    if (wm == 2u) {
        // REGION_CLAMP
        return u32(clamp(coord, i32(min_c), i32(max_c)));
    }
    // REGION_REPEAT: (c & min_c) | max_c
    return (u32(coord) & min_c) | max_c;
}

fn sample_texel_i(ux : i32, vy : i32) -> vec4<f32> {
    let tw = 1u << min(params.tex0.w & 0xFu, 10u);
    let th = 1u << min((params.tex0.w >> 16u) & 0xFu, 10u);
    let tx = wrap_coord(ux, params.clamp0.x, tw, params.clamp0.z & 0x3FFu, params.clamp0.z >> 16u);
    let ty = wrap_coord(vy, params.clamp0.y, th, params.clamp0.w & 0x3FFu, params.clamp0.w >> 16u);
    let psm = params.tex0.z;
    let l = locate(psm, params.tex0.x, params.tex0.y, tx, ty);
    let vram_total = arrayLength(&vram);
    let scale_sq = max(u32(params.vp_scale.z), 1u);
    let raw = select(0u, (vram[(l.word * scale_sq) % vram_total] >> l.shift) & l.mask, vram_total > 0u);
    let clut_total = arrayLength(&clut);

    if ((psm == 0x13u || psm == 0x1Bu) && clut_total > 0u) {
        let clut_slot = params.cfg1.w & 0xFFFFu;
        let cpsm16 = ((params.cfg1.w >> 20u) & 1u) != 0u;
        let cidx = clut_slot * 512u + (raw & 255u);
        let entry = clut[cidx % clut_total];
        return select(unpack_rgba8(entry), unpack_rgba16(entry), cpsm16);
    }
    if ((psm == 0x14u || psm == 0x24u || psm == 0x2Cu) && clut_total > 0u) {
        let clut_slot = params.cfg1.w & 0xFFFFu;
        let csa = (params.cfg1.w >> 16u) & 0xFu;
        let cpsm16 = ((params.cfg1.w >> 20u) & 1u) != 0u;
        let cidx = clut_slot * 512u + (((csa * 16u) + (raw & 15u)) & 511u);
        let entry = clut[cidx % clut_total];
        return select(unpack_rgba8(entry), unpack_rgba16(entry), cpsm16);
    }
    if (psm == 0x02u || psm == 0x0Au) {
        return unpack_rgba16(raw);
    }
    if (psm == 0x01u) {
        var a_u = (params.cfg0.z >> 8u) & 0xFFu;
        if (((params.cfg0.z >> 24u) & 1u) != 0u && (raw & 0xFFFFFFu) == 0u) {
            a_u = 0u;
        }
        return vec4<f32>(
            f32(raw & 0xFFu) / 255.0,
            f32((raw >> 8u) & 0xFFu) / 255.0,
            f32((raw >> 16u) & 0xFFu) / 255.0,
            f32(a_u) / 128.0
        );
    }
    return unpack_rgba8(raw);
}

fn sample_filtered(u_px : f32, v_px : f32, linear : bool) -> vec4<f32> {
    if (!linear) {
        return sample_texel_i(i32(floor(u_px)), i32(floor(v_px)));
    }
    let ux = u_px - 0.5;
    let vy = v_px - 0.5;
    let x0 = i32(floor(ux));
    let y0 = i32(floor(vy));
    let fx = ux - f32(x0);
    let fy = vy - f32(y0);
    let c00 = sample_texel_i(x0, y0);
    let c10 = sample_texel_i(x0 + 1, y0);
    let c01 = sample_texel_i(x0, y0 + 1);
    let c11 = sample_texel_i(x0 + 1, y0 + 1);
    return mix(mix(c00, c10, fx), mix(c01, c11, fx), fy);
}

fn eval_alpha_test(alpha_byte : u32) -> bool {
    let atst = params.cfg0.y;
    let aref = params.cfg0.z & 0xFFu;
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
    // cfg0.w bit0=tme, bit1=fst, bit2=tcc, bit3=mmag(linear)
    let flags0 = params.cfg0.w;
    let tme = (flags0 & 1u) != 0u;
    let fst = (flags0 & 2u) != 0u;
    let tcc = (flags0 & 4u) != 0u;
    let linear = (flags0 & 8u) != 0u;

    var col = in.color;
    if (tme) {
        let tw = f32(1u << min(params.tex0.w & 0xFu, 10u));
        let th = f32(1u << min((params.tex0.w >> 16u) & 0xFu, 10u));
        var u_px = 0.0;
        var v_px = 0.0;
        if (fst) {
            // GS 10.4 fixed-point U/V passed as floats in rec[15..16]
            u_px = in.stq.x * 0.0625;
            v_px = in.stq.y * 0.0625;
        } else {
            let inv_q = 1.0 / max(in.stq.z, 1e-6);
            u_px = in.stq.x * inv_q * tw;
            v_px = in.stq.y * inv_q * th;
        }
        let tex = sample_filtered(u_px, v_px, linear);
        let tfx = params.cfg1.x;
        if (tfx == 0u) {
            // MODULATE
            let rgb = min(tex.rgb * in.color.rgb * (255.0 / 128.0), vec3<f32>(1.0));
            let a = select(in.color.a, min(tex.a * in.color.a, 2.0), tcc);
            col = vec4<f32>(rgb, a);
        } else if (tfx == 1u) {
            // DECAL
            col = vec4<f32>(tex.rgb, select(in.color.a, tex.a, tcc));
        } else {
            // HIGHLIGHT / HIGHLIGHT2
            let fa = in.color.a * (128.0 / 255.0);
            let rgb = min(tex.rgb * in.color.rgb * (255.0 / 128.0) + vec3<f32>(fa), vec3<f32>(1.0));
            let a = select(tex.a, min(tex.a + in.color.a, 2.0), tfx == 2u);
            col = vec4<f32>(rgb, select(in.color.a, a, tcc));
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

    let out_a = select(col.a, params.vp_scale.w, (flags0 & 16u) != 0u);
    return vec4<f32>(clamp(col.rgb, vec3<f32>(0.0), vec3<f32>(1.0)), clamp(out_a, 0.0, 1.0));
}
