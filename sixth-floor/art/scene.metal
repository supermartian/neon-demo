// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include <metal_stdlib>
using namespace metal;
struct Frame {
    float4 eye, right, up, fwd, sun, key, zen, hor, params, shadowR, shadowU, shadowC, timing;
    float4 shafts[9], lastEye, lastRight, lastUp, lastForward;
};
struct Instance {
    float4 a, b, c, p, tint;
};
struct Vertex {
    float4 p, n, tint;
};
struct Geo {
    float4 pos [[position]];
    float3 world, n, localpos;
    float4 tint;
    float2 tex;
};
struct Raster {
    float4 pos [[position]];
    float2 uv;
};
float3 sunspace(float3 pos, constant Frame& f) {
    float3 q = (pos - f.shadowC.xyz) / f.shadowC.w;
    return float3(dot(q, f.shadowR.xyz), dot(q, f.shadowU.xyz), .5 - dot(q, f.sun.xyz) * .095);
}
vertex Geo worldVS(const device Vertex* pts [[buffer(0)]], const device Instance* inst [[buffer(1)]],
                   constant Frame& f [[buffer(2)]], constant uint2& mode [[buffer(3)]],
                   uint i [[vertex_id]], uint j [[instance_id]]) {
    Vertex pt = pts[i];
    float3 p = pt.p.xyz, n = pt.n.xyz;
    float4 tint = pt.tint;
    float3 localp = p;
    if (mode.x != 4) {
        Instance b = inst[j];
        float3 x = b.a.xyz, y = b.b.xyz, z = b.c.xyz;
        if (mode.x == 2) {
            p.xz *= mix(b.a.w, b.b.w, p.y);
            if (n.y == 0)
                n.y = b.a.w - b.b.w;
        }
        if (mode.x == 3)
            p = p * b.a.w + n * b.b.w;
        if (b.tint.w == 20.) {
            float3 s = p * 6.9 + b.p.xyz;
            float3 leaf = sin(s + 2.36 * cos(s.zxy));
            p *= 1. + .208 * leaf + .117 * leaf.zxy;
            n += leaf * .58;
        }
        localp = p * float3(length(x), length(y), length(z));
        p = x * p.x + y * p.y + z * p.z + b.p.xyz;
        n = x * n.x / max(dot(x, x), 1e-15) + y * n.y / max(dot(y, y), 1e-15) +
            z * n.z / max(dot(z, z), 1e-15);
        tint = b.tint;
    }
    float3 projected = p;
    if (mode.y == 2)
        projected.y = -.02 - p.y;
    float3 q = projected - f.eye.xyz;
    float4 clip = float4(dot(q, f.right.xyz) * .5625 / f.eye.w, dot(q, f.up.xyz) / f.eye.w, .0018,
                         dot(q, f.fwd.xyz));
    if (mode.y == 1) {
        clip = float4(sunspace(p, f), 1.);
        // Printed fish sit flush against the enamel. Only the free-swimming trunk casts a shadow.
        if (tint.w == 22. || tint.w == 18. || (tint.w == 17. && tint.y < .08))
            clip.z = -1.;
    }
    return {clip, p, normalize(n + float3(1e-12)), localp, tint, float2(pt.p.w, pt.n.w)};
}
vertex Raster fullVS(uint i [[vertex_id]]) {
    float2 uv = float2(i == 1 ? 2 : 0, i == 2 ? 2 : 0);
    return {float4(uv * float2(2, -2) + float2(-1, 1), 0, 1), uv};
}
float hash(float2 p) {
    float3 p3 = fract(p.xyx * float3(.1031, .1030, .0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}
float noise(float2 p) {
    float2 k = floor(p), t = fract(p);
    t = t * t * (3. - 2. * t);
    return mix(mix(hash(k), hash(k + float2(1, 0)), t.x),
               mix(hash(k + float2(0, 1)), hash(k + 1.), t.x), t.y);
}
float fbm(float2 p) {
    return .55 * noise(p) + .26 * noise(p * 2.23 + 31.) + .13 * noise(p * 4.72) + .06 * noise(p * 9.7);
}
constexpr sampler panoSampler(coord::normalized, s_address::repeat, t_address::clamp_to_edge,
                              mag_filter::linear, min_filter::linear, mip_filter::linear);
constexpr sampler tileSampler(coord::normalized, address::repeat, mag_filter::linear,
                              min_filter::linear, mip_filter::linear, max_anisotropy(3));
constexpr sampler probeSampler(coord::normalized, address::mirrored_repeat, mag_filter::linear,
                               min_filter::linear, mip_filter::linear);
constexpr sampler shadowSampler(coord::normalized, address::clamp_to_edge, filter::linear,
                                compare_func::less_equal);
#define SKY_INPUT texture2d<half> day [[texture(5)]], texture2d<half> dusk [[texture(6)]]
float3 atmosphere(float3 d, constant Frame& f, texture2d<half> day, texture2d<half> dusk, float lod) {
    float t = f.params.x, s = f.params.y;
    float y = saturate(d.y);
    float3 h = f.hor.rgb * f.hor.rgb, z = f.zen.rgb * f.zen.rgb;
    if (s == 1)
        return mix(h, z, y) * .19;
    if (s == 2)
        return mix(h, z, y);
    float3 key = f.sun.xyz;
    float S = saturate(dot(key, d));
    float u = atan2(d.z * key.x - d.x * key.z, d.x * key.x + d.z * key.z) * .15915494;
    float hgt = asin(y) * .63661977;
    float realH = clamp(asin(key.y) * .63661977, .05f, .95f);
    // Azimuth and solar elevation line up with the key light. Compress the zenith in low views.
    float v = hgt < realH ? hgt * .535 / realH : .535 + .465 * (hgt - realH) / (1. - realH);
    float2 uv = float2(.595 + u + .001 * sin(t * .16), 1. - v);
    float3 L = exp2(float3(day.sample(panoSampler, uv, level(lod)).rgb) * 9.) - 1.;
    float3 c = L * float3(.029, .032, .039);
    c = mix(c, c * float3(1.5, 1.14, .82), smoothstep(.4f, 1.65f, c.g));
    if (t >= 126 && t < 141) {
        float2 q = float2(.600 + u, 1. - hgt);
        float3 a = exp2(float3(dusk.sample(panoSampler, q, level(max(0.f, lod - 1))).rgb) * 9.) - 1.;
        float weight = (.27 * smoothstep(126.f, 129.f, t) + .64 * smoothstep(129.4f, 132.5f, t) -
                        .25 * smoothstep(134.5f, 136.6f, t)) *
                       (1. - smoothstep(137.f, 141.f, t));
        float3 warm = a * float3(.019, .013, .011) +
                      .63 * pow(max(c.g - .30f, 0.f), .72f) * float3(.94, .41, .12);
        c = mix(c, warm, weight);
    }
    c = mix(h * .84, c, smoothstep(-.058f, .12f, d.y));
    c += float3(1., .78, .44) *
         (.19 * pow(S, 9.) + 1.82 * pow(S, 310.) + 14. * smoothstep(.99965f, .99996f, S));
    return min(c, 18.f);
}
fragment half4 background(Raster in [[stage_in]], constant Frame& f [[buffer(0)]], SKY_INPUT) {
    float2 xy = (in.uv - .5) * float2(3.5555556, -2) * f.eye.w;
    float3 d = normalize(f.fwd.xyz + xy.x * f.right.xyz + xy.y * f.up.xyz);
    float3 col = atmosphere(d, f, day, dusk, .1);
    if (f.params.x >= 84.375 && f.params.x < 90.0) {
        float3 cloud = atmosphere(normalize(d + float3(.12, .13, -.06)), f, day, dusk, 1.0);
        float wash = smoothstep(.45f, 1.39f, cloud.g);
        col = mix(mix(cloud * float3(.23, .53, .97), cloud * float3(1.2, 1.08, 1.), wash), col,
                  smoothstep(87.f, 90.f, f.params.x));
    }
    if (f.params.x >= 80.625 && f.params.x < 84.375) {
        float3 dayColor = col;
        float3 cue = normalize(d + float3(.14, .27, .04));
        float3 cloud = min(atmosphere(cue, f, day, dusk, 1.45), 1.2f);
        float3 gradient =
            mix(float3(.104, .232, .617), float3(.012, .052, .33), saturate(d.y * 1.9 + .37));
        col = gradient + cloud * .073;
        float2 r = in.uv - float2(.48, .44);
        col += float3(.046, .024, .021) * smoothstep(.075f, .39f, length(r));
        float disk = length(d - f.sun.xyz);
        col += float3(1., .627, .205) * (.74 * exp(-20. * disk) + .076 * exp(-7. * disk));
        col += float3(1., .926, .729) * 8.6 * (1. - smoothstep(.047f, .052f, disk));
        col = mix(dayColor, col, smoothstep(80.625f, 81.43f, f.params.x));
    }
    if (f.params.y == 1) {
        float2 p = d.xy * 1.8 + d.zx * .25;
        float gel = fbm(p * 5.5 + f.params.x * float2(.035, .082));
        col += float3(.002, .011, .024) * saturate(gel * gel * 3. - .2);
    }
    return half4(half3(col), 0);
}
fragment half4 reflection(Geo in [[stage_in]], constant Frame& f [[buffer(0)]]) {
    if (f.params.x >= 144.64) {
        if (in.world.y < -.0099 || in.tint.w == 7.)
            discard_fragment();
        float3 c = in.tint.w == 14. ? float3(.195, .124, .071) : in.tint.rgb * in.tint.rgb;
        float nd = dot(normalize(in.n), f.sun.xyz);
        return half4(half3(c * (.31 + 1.17 * saturate(nd))), 1.);
    }
    return half4(half3(in.tint.xyz * (.20 + 1.09 * abs(dot(normalize(in.n), f.sun.xyz)))), 1.);
}
float penumbra(depth2d<float> shadows, float3 q, float nd) {
    float2 uv = q.xy * float2(.5, -.5) + .5;
    float margin = saturate((1. - max(abs(q.x), abs(q.y))) * 7.);
    if (margin <= 0.)
        return 1;
    float slope = sqrt(saturate(1. - nd * nd)) / max(.14f, abs(nd));
    float ref = q.z - .000044 - .000094 * slope;
    float2 a = float2(.94, .38) / 3072.;
    float2 b = float2(-a.y, a.x);
    float p = .32 * shadows.sample_compare(shadowSampler, uv, ref);
    p += .17 * (shadows.sample_compare(shadowSampler, uv + a, ref) +
                shadows.sample_compare(shadowSampler, uv - a, ref) +
                shadows.sample_compare(shadowSampler, uv + b, ref) +
                shadows.sample_compare(shadowSampler, uv - b, ref));
    return mix(1.f, p, margin);
}
// Build a real tangent-space normal map at startup, with two sample scales for
// the overlapping edges of the scales and the much finer surface striations.
float reliefHeight(texture2d<float, access::read> src, int2 px) {
    float3 a = src.read(uint2(clamp(px, int2(0), int2(src.get_width() - 1, src.get_height() - 1)))).rgb;
    return dot(a, float3(.28, .56, .16));
}
kernel void emboss(texture2d<float, access::read> src [[texture(0)]],
                   texture2d<float, access::write> dst [[texture(1)]],
                   uint2 id [[thread_position_in_grid]]) {
    int2 p = int2(id);
    float2 d = 0.;
    for (int j = 0; j < 2; ++j) {
        int2 k = int2(1 + j * 2, 0);
        float2 g = float2(reliefHeight(src, p - k) - reliefHeight(src, p + k),
                          reliefHeight(src, p - k.yx) - reliefHeight(src, p + k.yx));
        d += g * (j ? .54 : 1.5);
    }
    dst.write(float4(.5 + .5 * normalize(float3(d, 1.)), saturate(2.8 * length(d))), id);
}
float3 microNormal(float3 normal, float3 pos, float2 uv, float2 grad) {
    float3 x = dfdx(pos), y = dfdy(pos);
    float2 a = dfdx(uv), b = dfdy(uv);
    float3 A = cross(y, normal), B = cross(normal, x);
    float3 u = A * a.x + B * b.x, v = A * a.y + B * b.y;
    float f = rsqrt(max(1.e-22f, max(dot(u, u), dot(v, v))));
    return normalize(normal + (grad.x * u + grad.y * v) * f);
}

fragment half4 surface(Geo in [[stage_in]], constant Frame& f [[buffer(0)]],
                       depth2d<float> shadows [[texture(0)]], texture2d<half> reflected [[texture(1)]],
                       texture2d_array<half> albedo [[texture(2)]],
                       texture2d_array<half> normals [[texture(3)]], SKY_INPUT,
                       texture2d<half> probe [[texture(7)]], texture2d<half> fishBase [[texture(10)]],
                       texture2d<half> fishNormal [[texture(11)]], texture2d<half> fur [[texture(12)]],
                       texture2d<half> furNormal [[texture(13)]],
                       texture2d<half> terrain [[texture(14)]],
                       texture2d<half> enamelMap [[texture(15)]]) {
    float3 P = in.world, N = normalize(in.n), v = f.eye.xyz - P;
    float D = length(v);
    v /= max(D, .00001f);
    if (dot(v, N) < 0)
        N = -N;
    bool tracking = in.tint.w > 31.5;
    int m = int(in.tint.w + .5) & 31;
    float3 key = f.sun.xyz;
    float shadow = penumbra(shadows, sunspace(P, f), dot(key, N));
    float t = f.params.x, s = f.params.y;
    if (m >= 24 && m <= 27) {
        float3 refl = reflect(-v, N);
        float glint = saturate(dot(refl, key));
        float3 sky = atmosphere(refl, f, day, dusk, 1.24);
        float3 room = float3(probe.sample(probeSampler, .5 + .49 * refl.xy, level(.62)).rgb);
        float3 env = mix(room, sky, smoothstep(-.04f, .38f, refl.y));
        float rim = 1. - saturate(dot(N, v));
        if (m == 27)
            return half4(half3(float3(2.14, 1.22, .43) * (.52 + shadow)), 1);
        if (m == 26) {
            float2 p = refl.xy;
            float ridge = fbm(p.xx * float2(6.3, 3.) + 3.14) * .37 + noise(p * 29.) * .026 - .26;
            float outSky = smoothstep(ridge - .012, ridge + .018, p.y);
            float3 c = mix(room * float3(.097, .075, .045), sky * float3(.031, .043, .067), outSky);
            c += float3(.51, .178, .068) * rim * rim + float3(.013, .007, .004);
            float r = distance(refl, normalize(float3(.48, .35, -.92)));
            c += float3(1, .83, .61) * (.89 * exp(-11. * r) + 6. * (1. - smoothstep(.097, .123, r)));
            return half4(half3(c), 1);
        }
        if (m == 25) {
            float grain = noise(in.localpos.xy * 389.) - .5;
            float3 c = float3(.019, .011, .009) + env * .23;
            float card = smoothstep(.92f, .98f, cos(5. * refl.y + 1.26 * refl.x));
            c += float3(1., .81, .47) * (card * .99 + 4. * pow(glint, 38.));
            c += float3(.49, .68, .97) * .22 * smoothstep(.37f, .64f, refl.y);
            c *= mix(float3(1.), float3(1.14, .562, .162), smoothstep(82.37f, 83.34f, t));
            return half4(half3(c * (1. + grain * .32)), 1);
        }
        // Injection seam, crazing and narrow directional scuffs in bind coordinates.
        float2 p = in.tex;
        float mBeak = in.tint.x, se = abs(in.tint.y);
        float h = fbm(p * 44.33);
        float orangePeel = noise(487. * p + .28 * h);
        float distress = 0., grain = noise(p * 1061.);
        for (int i = 0; i < 4; i++) {
            p = float2(.762 * p.x - .647 * p.y, .647 * p.x + .762 * p.y) + float(i + 2);
            float2 cell = p * float2(57., 21.);
            float line = abs(
                fract(cell.x + .057 * noise(3. * cell) + .038 * grain + .088 * noise(1.56 * cell.yx)) -
                .5);
            float scratch = (1. - smoothstep(.002f, .046f, line)) * smoothstep(.55f, .77f, noise(cell));
            distress = max(distress, scratch);
        }
        float seam = exp(-1800. * abs(in.tex.x - .391 - .00032 * grain));
        float pits = smoothstep(.8f, .97f, orangePeel) * smoothstep(.52f, .71f, h);
        float wear = (.5 - h) * .14 + (orangePeel - .5) * .052 + .048 * (grain - .5);
        float rough = saturate(.31 + wear + distress * .44);
        float3 resin = mix(float3(.373, .0065, .0052), float3(.415, .013, .0056), mBeak);
        resin *= .75 + .39 * h + .216 * orangePeel + .284 * grain - .23 * seam;
        float x = saturate(in.tex.x * 1.06), thin = smoothstep(.74f, .99f, se);
        float3 c =
            resin * (.62 + .28 * x + .14 * N.y + 1.4 * saturate(dot(key, N))) * (.73 + .27 * shadow);
        c += float3(.29, .029, .004) * thin * (.37 + x) + float3(.11, .007, .002) * x * x;
        float fresnel = .021 + .72 * pow(rim, 4.);
        c += min(env, 2.) * fresnel * (.97 - rough);
        float hot = pow(glint, 46. + 170. * (1. - rough));
        float edge = pow(rim, 2.5);
        float scatter = .21 + .79 * smoothstep(.35f, .9f, x);
        c += float3(1., .39, .067) * (edge * scatter * 1.53 + thin * thin * thin * .21 * scatter);
        c += float3(1., .72, .35) * (hot * 3.37 + pow(rim, 7.) * 2.77) * (.16 + .84 * shadow);
        c += float3(.58, .28, .19) * (pits * .196 + distress * .126 + .116 * seam) * (.38 + x + edge);
        float striation = pow(saturate(noise(in.tex * float2(85., 650.))), 4.);
        c += float3(.35, .31, .24) * striation * .076;
        float lip = pow(saturate(se), 9.) + .58 * edge;
        c += float3(1., .41, .105) * lip * (.175 + 2.26 * x * x) * (.41 + 1.19 * shadow);
        c +=
            float3(.46, .048, .012) * (.34 + .66 * x) * smoothstep(.61, .96, se) * step(0., -in.tint.y);
        return half4(half3(c), 1);
    }
    if (m == 5 && in.tex.x > 3.5 && t >= 72 && t < 81.71) {
        // Warp-locked crosshatching. Fade individual threads near silhouettes.
        float2 fabric = (in.tex - float2(4., 0.)) * float2(72., 81.);
        float2 w = fwidth(fabric);
        float2 twine = sin(6.283185 * (fabric + .063 * sin(fabric.yx * 1.8) + .13 * sin(fabric * .37)));
        float2 inked = smoothstep(.57f, .95f, twine) * (1. - smoothstep(.17f, .57f, w));
        float fold = abs(dot(N, v));
        float k = (.14 + .61 * fold + .18 * shadow) *
                  mix(1.f, .069f, max(inked.x, inked.y) * (.725 + .237 * inked.y));
        k *= .82 + .16 * cos(in.tex.y * 116. + in.tex.x * 21.) + .09 * sin(84. * in.tex.x);
        if (in.tint.b > in.tint.r)
            k = .018;
        return half4(half3(k), 1.);
    }
    if (m == 21) {
        float2 pos = in.tex;
        float r = length(pos);
        float q = t < 100. ? t - 22.5 : t - 144.39;
        float2 uv = .5 + pos / .449;
        float ridges = fbm(pos * 64. + float2(t * .203, -t * .18));
        float3 face = normalize(N + float3(.028 * (ridges - .5), 0, .027 * (fbm(207. * pos) - .5)));
        // Refract the printed surface below a rippling film of water.
        uv += (face.xz * .031 + v.xz * .012) * saturate(1. - pow(r / .223, 4.));
        float3 base = float3(enamelMap.sample(probeSampler, uv).rgb);
        float3 second = float3(enamelMap.sample(probeSampler, float2(1. - uv.x, uv.y - .365)).rgb);
        float pigment = (1. - smoothstep(.073f, .202f, q)) * (t < 100 ? 1.f : 0.f);
        float2 motifUV = (uv - float2(.5, .664)) * float2(.981, 1.63);
        float mask = smoothstep(.532f, .555f, uv.y) * (1. - smoothstep(.311f, .361f, length(motifUV)));
        base = mix(base, second, pigment * mask);
        float2 sunlit = pos * float2(21., 34.) + face.xz * 1.15;
        float weave =
            sin(sunlit.x * 5.31 + 2.62 * sin(4.47 * sunlit.y + t * 1.63) + .32 * sin(sunlit.y * 4.)) *
                .5 +
            .5;
        float caustic = pow(weave, 7.);
        float fleck = pow(saturate(1. - abs(ridges - .46) * 3.), 12.);
        float3 ink = base * base * float3(.471, .555, .702);
        ink *= .684 + .303 * shadow + .13 * (ridges - .5);
        ink *= 1. - .42 * smoothstep(.163f, .227f, r);
        ink += ink * shadow * (.13 * caustic + .116 * fleck + .48 * caustic * length(face.xz));
        float3 ray = reflect(-v, face);
        float3 sky = atmosphere(ray, f, day, dusk, 1.91);
        float3 walls = float3(probe.sample(probeSampler, .5 + ray.xz * .68, level(1.76)).rgb);
        float rim = pow(saturate(1. - dot(v, face)), 3.6);
        float3 reflected = mix(walls, sky, smoothstep(.23f, .92f, ray.y));
        float shine =
            pow(saturate(dot(ray, key)), 335.) * 9.44 + pow(saturate(dot(ray, key)), 62.) * .882;
        ink = mix(ink, reflected, .059 + .62 * rim + .41 * length(face.xz));
        ink += float3(1., .91, .72) * shine * (.1 + .9 * shadow);
        return half4(half3(min(ink, 11.f)), .59h);
    }
    if (m == 22) {
        bool bead = in.tint.x > .86;
        if (!bead) {
            float2 uv = P.xy + P.z * float2(.96, .82);
            float capillary = fbm(uv * 235. + float2(4.1 * t, t * 8.2));
            N = normalize(
                N + float3(capillary - .5, noise((uv - .3) * 911.) - .5, noise(uv * 277.) - .5) * .31);
        }
        float3 ray = reflect(-v, N);
        float3 bend = refract(-v, N, .754f);
        float rim = pow(1. - saturate(dot(v, N)), 2.36);
        float3 panel = float3(probe.sample(probeSampler, .5 + bend.xy * .83 + P.xz, level(.53)).rgb);
        float3 sky = atmosphere(ray, f, day, dusk, 1.21);
        float spec = pow(saturate(dot(ray, key)), 129.) + pow(saturate(dot(bend, -key)), 84.);
        float3 caustic = panel * .89 + .039 * float3(.83, .95, 1.26);
        float3 c = mix(caustic, sky * 1.23, .024 + .83 * rim);
        c += float3(1., .88, .66) * (spec * 14. + rim * .25);
        float glint = pow(saturate(dot(ray, normalize(float3(-.48, .35, .62)))), 53.);
        c += glint * float3(2.87, 4.61, 8.69);
        if (bead) {
            float edge = pow(saturate(1. - abs(dot(N, v))), 1.9);
            c += .33 * edge * (.58 + .52 * N.y);
            c += .86 * pow(saturate(dot(-N, key)), 18.);
        }
        float a = bead ? .638 : .075;
        return half4(half3(min(c, 14.f)), half(saturate(a + .61 * rim + spec * 11. + glint * 5.)));
    }
    if (m == 17 || m == 18) {
        float2 tc = in.tex;
        float4 coat = float4(fishBase.sample(probeSampler, tc));
        float4 nm = float4(fishNormal.sample(probeSampler, tc));
        float3 surf = microNormal(N, P, tc, (nm.xy * 2. - 1.) * .75);
        if (coat.r < .062 && m == 18)
            discard_fragment();
        float xpos = f.params.x, scan = in.tint.x;
        float facing = dot(normalize(in.n), v);
        if (s == 1 && m == 17 && facing < -.04)
            discard_fragment();
        float under = s == 1 ? 1.f : in.tint.y;
        float grazing = pow(1. - saturate(dot(surf, v)), 2.36f);
        float3 silk = coat.rgb * coat.rgb;
        float3 K = normalize(float3(-.43, .84, .45));
        float3 L = s == 1 ? K : normalize(mix(key, K, smoothstep(24.04f, 24.375f, t)));
        float facingSun = dot(L, surf);
        float3 reflectedRay = reflect(-v, surf);
        float gloss = saturate(dot(reflectedRay, L));
        float3 world = P;
        if (t < 24.375) {
            float dt = max(0.f, t - 23.313) * .20;
            float3 origin =
                float3(-.037 + .71 * dt, .1198 + dt * (2.083 - 4.905 * dt), .052 - .145 * dt);
            world = mix(P, (P - origin) / .0915, smoothstep(23.68f, 24.375f, t));
        }
        float beam =
            sin(world.x * 6. - world.y * 9. + 1.4 * sin(world.x * 7. + xpos * 2.8) + xpos * 3.);
        float caustic = pow(saturate(.5 + .5 * beam), 6.);
        float shade = s == 1 ? .85 : mix(.88 * shadow, .85, smoothstep(24.04f, 24.375f, t));
        float3 deep = mix(float3(.56, .71, .91), float3(1.1, 1.08, .98), surf.y * .5 + .5);
        float3 living =
            silk * (deep * .42 + shade * (.25 + max(facingSun, 0.f) * 1.16 + caustic * .47));
        float3 pearl = 1.6 * pow(gloss, 83.) * float3(1, .89, .56) + .26 * pow(gloss, 15.) +
                       grazing * float3(.065, .21, .29);
        living += pearl * (.54 + nm.a) * under;
        living += float3(.97, .63, .22) * nm.a * max(surf.y, 0.f) * .14;
        if (m == 18)
            living += .091 * abs(facingSun) * float3(.99, .55, .14);
        if (s == 0.) {
            float3 airborne = living;
            float2 pt = float2(.5, .135) + float2(-P.x, P.z) / .449;
            float3 glaze = float3(enamelMap.sample(probeSampler, pt).rgb);
            float film = smoothstep(.036f, .245f, xpos - 22.5);
            if (film < .002)
                discard_fragment();
            living =
                mix(glaze * glaze * float3(.52, .617, .744), living, .03 + .35 * film + .62 * under);
            living += float3(1, .96, .81) * pow(gloss, 18.) * .32 * under;
            living = mix(living, airborne, smoothstep(23.75f, 24.375f, t));
        }
        // The radiographic exposure travels from the tail to the head.
        float density = dot(coat.rgb, float3(.22, .44, .34));
        float detail = nm.a * .38 + .085 * caustic;
        float3 film = float3(.45, .73, 1.04) * (.035 + density * .25 + detail + grazing * .88);
        film += float3(.41, .72, .96) * pow(gloss, 23.) * .44;
        float coverage = m == 18 ? .78 : clamp(.195 + nm.a * .46 + grazing * .67, .08, .93);
        float wipe = smoothstep(tc.x * .68f, tc.x * .68f + .31f, scan);
        float opening =
            1. - smoothstep(.064f, .195f, length((tc - float2(.589, .494)) * float2(1.17, .6)));
        coverage *= 1. - smoothstep(30.f, 34.f, xpos) * opening;
        coverage *= 1. - smoothstep(33.25f, 36.55f, xpos);
        return half4(half3(mix(living, film, wipe)), half(mix(1.f, coverage, wipe)));
    }

    bool clay = s == 2;
    float3 absN = abs(N);
    float3 base = in.tint.rgb * in.tint.rgb;
    float3 lp = in.localpos;
    float3 tangent = absN.z > absN.x ? float3(1, 0, 0) : float3(0, 0, 1);
    if (absN.y > .76)
        tangent = float3(1, 0, 0);
    float3 bitan = absN.y > .76 ? float3(0, 0, -1) : float3(0, -1, 0);
    float2 loc = float2(dot(lp, tangent), dot(lp, bitan));
    float2 plane = float2(dot(P, tangent), dot(P, bitan));
    float2 st = P.xy + float2(.37, .62) * P.z;
    float cavity = 1, rough = .67;
    float2 tex = loc;
    uint j = 0;
    float scaleN = .23;
    if (m == 1) {
        tex = plane * .223;
        j = 1;
        scaleN = .56;
    }
    if (m == 3 || m == 13) {
        tex = loc * (clay ? 4.1 : .64) + .29;
        j = 2;
        scaleN = .53;
    }
    if (m == 4) {
        tex = loc * (clay ? .83 : .41);
        j = 3;
        scaleN = 1.09;
    }
    if (m == 5 || m == 11 || m == 9) {
        tex = loc * (clay ? 7. : 1.12);
        j = (m == 5 && clay) ? 5 : 4;
        scaleN = .65;
    }
    if (m == 20) {
        tex = plane * .54;
        j = 6;
        scaleN = 1.15;
    }
    if (m == 6 || m == 19) {
        tex = plane * .063;
        j = 6;
        scaleN = .75;
    }
    if (m == 12) {
        tex = plane * .49;
        j = 0;
        scaleN = 1.6;
    }
    float2 dx = dfdx(tex), dy = dfdy(tex);
    if (m != 23 && m != 14 && m != 2 && m != 15 && m != 16 && m != 7 && m != 8 && m != 10 && m != 0) {
        float3 a = float3(albedo.sample(tileSampler, tex, j, gradient2d(dx, dy)).rgb);
        float4 micro = float4(normals.sample(tileSampler, tex, j, gradient2d(dx, dy)));
        float2 nm = micro.rg * 2. - 1.;
        float2 ao = micro.ba;
        cavity = .44 + .56 * ao.x;
        rough = ao.y;
        if (m == 1) {
            float2 stainUV = plane * .120 + float2(.6, .3);
            float3 dirt = float3(albedo.sample(tileSampler, stainUV, 7).rgb);
            float3 crack = float3(albedo.sample(tileSampler, plane * .427, 0).rgb);
            float streak = fbm(plane * float2(2.75, .224) + .2) - .48;
            float2 tile = abs(fract(plane * float2(1.76, 2.74)) - .5);
            float seam = smoothstep(.479f, .5f, max(tile.x, tile.y)) * (1. - saturate(D / 30.));
            float edge = smoothstep(.28f, .49f, fract(plane.y / 3. + .5)) * .15;
            float stains = clamp((dirt.g - .49) * 2.7 + streak * .47, -.82f, .34f);
            base *= clamp(float3(1. + stains - seam * .17 - edge) + 1.59 * (a - float3(.54, .51, .46)) +
                              1.12 * (crack - float3(.49, .44, .34)),
                          .10, 1.56);
            base = mix(base, base * float3(.69, .82, .43), saturate((.4 - dirt.r) * 4.));
        }
        if (m == 3 || m == 13) {
            float rust = saturate((.33 - a.g) * 3.75);
            float wear = noise(loc * float2(283, 19) + .127) * .15;
            rough = clamp(.12f + rust * .71 + wear, .14f, .91f);
            base *= .67 + a.r * .69;
            if (m == 3)
                base = mix(base, float3(.197, .063, .018), rust * (clay ? .21 : .42));
            if (m == 13)
                base *= 1. - .69 * smoothstep(.66f, .94f, rust) * saturate(.4 + 3. * wear);
        }
        if (m == 4)
            base *=
                clamp(.95 + (a.r - .33) * 4.9 + (noise(tex * float2(9., 390.)) - .5) * .20, .28, 1.68);
        if (m == 5 || m == 11 || m == 9) {
            float y = a.g - (j == 5 ? .443 : .667);
            float linen =
                .14 * sin(tex.y * 946.) * sin(tex.x * 1128.) * (1. - saturate(length(dx) * 920.));
            base *= clamp(.99 + y * 2.4 + linen, .55, 1.43);
        }
        if (m == 19) {
            float2 ground = P.xz + float2(6. * sin(.018 * P.z), 9. * sin(.021 * P.x));
            float2 uv = ground / 251. + .51;
            float3 patch = float3(terrain.sample(tileSampler, uv).rgb);
            float cloud =
                .47 + .63 * smoothstep(.16f, .69f, fbm(ground * .009 + float2(-.01 * t, .52)));
            base = mix(base, patch * patch * float3(.67, .85, .73), .81) * cloud *
                   clamp(1. + (a.g - .39) * 2., .53, 1.55);
        }
        if (m == 20) {
            float clump = fbm((P.xz + P.y * float2(.73, .31)) * 2.68) + .16 * sin(P.y * 17.);
            if (clump + .22 * abs(dot(v, N)) < .37)
                discard_fragment();
            base *=
                clamp((clump - .17) * 2.47 + (a.g - .39) * 3., .19, 1.86) * (.68 + .53 * saturate(N.y));
            base += float3(.106, .109, .019) * max(0.f, clump - .41);
        }
        if (m == 6)
            base *=
                clamp(float3(1.0) + (a - float3(.45, .38, .14)) * float3(3.98, 4.1, .75), .21, 1.78);
        if (m == 12)
            base *= clamp(.97 + (a.g - .44) * 1.86, .26, 1.44);
        float3 change = (tangent * nm.x - bitan * nm.y) * scaleN;
        N = normalize(N + change - N * dot(N, change));
    }
    float iris = 0;
    if (m == 14) {
        float2 fc = in.tex;
        float3 strand = float3(fur.sample(probeSampler, fc).rgb);
        float2 relief = float2(furNormal.sample(probeSampler, fc).rg) * 2. - 1.;
        iris = in.tint.y;
        float warm = smoothstep(.028f, .23f, strand.r - strand.b) * (1. - iris);
        float3 silk = strand * float3(1.0 + .26 * warm, 1.0 + .028 * warm, 1.0 - .125 * warm);
        base = silk * silk * (.74 + .26 * in.tint.x) * float3(1.04, 1., 1.01);
        N = microNormal(N, P, fc, relief * float2(.31, -.31));
    }
    float3 refl = reflect(-v, N);
    float rim = pow(1 - saturate(dot(v, N)), 3.);
    float nd = dot(key, N);
    float spec = saturate(dot(key, refl)), a = f.zen.w;
    float3 amb = mix(float3(.69, .52, .36), float3(.67, .94, 1.34), saturate(.53 + .54 * N.y));
    float3 sunColor = f.key.rgb * f.key.rgb;
    float3 direct = sunColor * (max(nd, 0.f) * shadow * (clay ? 2.05 : 1.47));
    float3 bounce = .082 * float3(1, .69, .45) * saturate(-nd);
    float3 col =
        base * (cavity * (a * amb * (clay ? .52 : .72) + bounce) + direct * (.48 + .52 * cavity));
    float3 shine = pow(spec, mix(235.f, 22.f, rough)) * sunColor * shadow;
    if (m == 2 || m == 15 || m == 16) {
        float3 mirror = atmosphere(refl, f, day, dusk, 1.42);
        float2 r = refl.xy + refl.zx * .23;
        float2 cardUV = float2(.5, .5) + float2(.61, -.92) * r + P.xy * .026;
        float3 wall = f.hor.w == 1. ? float3(.26, .245, .19)
                                    : float3(probe.sample(probeSampler, cardUV, level(1.75)).rgb);
        float tower = 1. - smoothstep(.13f, .24f, refl.y + .27 * noise(floor(r * 6.)));
        mirror = mix(mirror, wall * 1.15, tower * .93);
        if (t >= 110.625 && t < 116.25 && m == 2 && D < 9) {
            constexpr sampler ms(coord::normalized, address::clamp_to_edge, filter::linear);
            mirror = mix(
                mirror,
                float3(reflected.sample(ms, in.pos.xy / float2(1920, 1080) + .0023 * noise(loc * 1.57))
                           .rgb) *
                    1.64,
                smoothstep(110.625f, 111.6f, t) * (1. - smoothstep(115.3f, 116.25f, t)) *
                    (1. - smoothstep(7.f, 9.f, D)));
        }
        if (m == 16) {
            float2 n = float2(dot(N, f.right.xyz), dot(N, f.up.xyz));
            float2 bend = .5 + float2(-.435, .48) * n * (.89 + .21 * dot(n, n)) + .03 * sin(t * .48);
            float3 lens = float3(probe.sample(probeSampler, bend, level(.98)).rgb);
            col = mix(lens * 1.24, mirror, .116 + .80 * rim);
            col += float3(.009, .026, .04) + .11 * rim + 8. * pow(spec, 270.);
        } else {
            float stain = float(albedo.sample(tileSampler, loc * 1.1, 7).g);
            float curtain = sin(loc.x * 45. + 1.35 * sin(loc.x * 7.) + loc.y * .37);
            col = base * (.52 + .24 * curtain) * (.41 + .49 * shadow) +
                  mirror * (.214 + .52 * rim) * (m == 15 ? .31 : 1.) + pow(spec, 180.) * shadow * 5.;
            col *= clamp(1. + (stain - .5) * .82, .67, 1.22);
        }
    } else if (m == 3 || m == 13) {
        float3 gleam = mix(float3(1), base, m == 3 ? .48 : .055);
        float3 env = atmosphere(refl, f, day, dusk, 4.7);
        if (clay)
            env = mix(float3(.043, .023, .012), float3(1.35, .87, .39),
                      smoothstep(.41f, .91f, dot(refl, key))) *
                  (.25 + .75 * shadow);
        col += gleam * (shine * (m == 3 ? 2.1 : 1.21) + (.061 + .32 * rim) * env * (1. - rough * .56));
    } else if (m == 4)
        col += .19 * shine;
    else if (m == 5 || m == 11) {
        float trans = max(-nd, 0.f);
        col += base * (trans * (m == 11 ? .74 : .31) + rim * (m == 11 ? .54 : .2)) * sunColor;
        if (m == 11)
            col += .12 * rim * sunColor * (.4 + shadow);
    } else if (m == 6 || m == 19 || m == 20)
        col += base * abs(nd) * .34 + base * .12;
    else if (m == 7) {
        float2 waves = P.xz * float2(2.2, 9.) + t * float2(.13, .92);
        float w = noise(waves) + .37 * noise(waves * 3.4 - t);
        float3 rr = normalize(refl + float3(.12, w - .62, .01) * .34);
        float3 waterSky = atmosphere(rr, f, day, dusk, 2.);
        float mottle = noise(P.xz * .074);
        col = mix(base * float3(.31, .385, .30), min(waterSky, 2.2), .165 + .67 * rim) *
              (.34 + .66 * shadow) * (.72 + .34 * mottle);
        if (t >= 144.64) {
            constexpr sampler ms(coord::normalized, address::clamp_to_edge, filter::linear);
            float2 ripple = float2(.004 * (noise(waves * 1.75) - .5), .012 * (w - .67));
            float3 image = float3(reflected.sample(ms, in.pos.xy / float2(1920, 1080) + ripple).rgb);
            col = mix(col, image, (.29 + .52 * rim) * smoothstep(144.64f, 145.95f, t));
        }
        col *= float3(1.06, 1., .85);
        col += pow(saturate(dot(rr, key)), 175.) * 7 * shadow;
    } else if (m == 23) {
        // A moving water veil alternates between the reflected sky, sunlight and aerated foam.
        bool bead = in.tint.r > .79;
        float2 drift = float2(P.x + P.z * .53 - 4.1 * t, P.y - .81 * t);
        float filaments = fbm(drift * float2(16., 9.));
        float cells = noise(drift * float2(113., 83.) + filaments * 1.74);
        float rind = 1. - smoothstep(.017f, .079f, abs(cells - .52));
        if (!bead && filaments + .18 * cells < .28 + .74 * saturate(P.y * .93))
            discard_fragment();
        float3 ray = normalize(refl + float3(cells - .45, filaments - .61, .0) * .82);
        float3 ice = min(atmosphere(ray, f, day, dusk, 1.6), float3(1.65, 1.54, 1.26));
        float foam = saturate(.21 * rim + .37 * rind + .69 * filaments + .5 * P.y + .45 * float(bead));
        col = mix(float3(.085, .182, .215), ice, .28 + .28 * rim) + foam * base * .85;
        float flash = pow(saturate(dot(ray, key)), 21.) * 3.4;
        col += float3(1.18, .89, .46) *
               (flash + rim * (.43 + .73 * foam) + .9 * smoothstep(.81f, .94f, cells));
    } else if (m == 8)
        col = base * 4.65;
    else if (m == 14) {
        float grazing = pow(1. - saturate(dot(v, N)), 2.15f);
        float3 velvet = float3(1., .77, .54) * grazing * (.037 + .21 * saturate(.41 + nd) * shadow);
        col += base * (.124 + .061 * saturate(-nd)) + velvet;
        col = mix(col,
                  base * float3(.91, 1.05, .92) * (.96 + .87 * shadow * max(0.f, nd)) +
                      float3(1., .94, .71) * (.14 * grazing + 1.62 * pow(spec, 134.)),
                  iris);
    } else if (m == 9) {
        float k = noise(loc * float2(210., 338.) + .51 * sin(st.y * 291.));
        col = col * (.84 + .32 * k) + .09 * base + .29 * rim * sunColor * (.48 + .52 * shadow) +
              .11 * pow(spec, 11.) * shadow;
    } else if (m == 10)
        col = in.tint.rgb * (.26 + .46 * abs(nd) + 1.67 * rim);
    if (m == 13 && ((t >= 18.75 && t < 24.375) || (t >= 141.5 && t < 146.25))) {
        float2 xz = t < 120 ? P.xz : P.xz - float2(.392, 6.746);
        float r = length(xz);
        float q = clamp(t - (t < 120 ? 22.5f : 144.39f), -.5f, 1.85f);
        float ring = max(.012f, q * .27f);
        float pulse = sin(286. * (r - ring) + .67 * noise(xz * 107.)) *
                      exp(-164. * (r - ring) * (r - ring)) * smoothstep(-.02f, .11f, q);
        float weave = fbm(xz * 39. + float2(t * .66, -t * .175));
        float gleam = sin((weave - .45) * 14. + pulse * 3.);
        float sparkle = pow(max(gleam, 0.f), 9.);
        float inside = 1. - smoothstep(.195f, .231f, r);
        col = mix(col,
                  col * float3(.74, .79, .81) * (.94 + .13 * pulse) +
                      float3(1, .84, .59) * (.34 * sparkle + .42 * pow(max(pulse, 0.f), 6.)),
                  inside);
    }
    if (t >= 84.375 && t < 90.0) {
        // Sun transmitted through stretched cotton and the overlapping barbs.
        float3 original = col;
        float grade = smoothstep(85.2f, 87.64f, t);
        if (m == 11) {
            float white = smoothstep(.11f, .55f, base.r);
            float edge = pow(1. - saturate(dot(N, v)), 1.41f);
            float light = saturate(-nd);
            float sheen = pow(light, 5.8) * (.28 + .72 * grade);
            col = col * float3(.938, .938, 1.049) +
                  white * (float3(.96, .609, .34) * (.034 + sheen) * (.42 + .58 * shadow));
            col += float3(1., .63, .39) *
                   (edge * (.07 + .47 * white) + .63 * white * shadow * grade * light);
            col += float3(.12, .17, .24) * (1. - white) * grade * sheen * .62;
        } else if (m == 1 || m == 4 || m == 6 || m == 5 || m == 12) {
            col += base * (float3(.69, .47, .29) * saturate(N.z) * .64 + float3(.25, .16, .105));
        }
        col = mix(col, original, smoothstep(87.68f, 90.f, t));
    }
    if (m == 11 && t >= 82.35 && t < 84.375) {
        float graze = pow(1. - saturate(dot(N, v)), 1.53);
        float edgeLit = smoothstep(.46f, .92f, N.x + .2 * N.y);
        col += float3(3.84, 1.84, .63) * edgeLit * (.3 + shadow);
        col += float3(1., .48, .19) * shadow * pow(saturate(nd + .56), 4.1) * .63;
        col = col * float3(1.29, 1.206, 1.14) + float3(1., .55, .25) * graze * (.23 + .91 * shadow);
        col += float3(1., .645, .28) * shadow * (4.31 * pow(saturate(nd + .31), 1.4) + 1.73 * graze);
    }
    if (s == 1 && m != 8 && m != 10 && base.r < base.b * 2.)
        col += float3(.075, .165, .225) * rim;
    if (s == 4 && t >= 95.625 && t < 131.25 && P.y < 14.) {
        float cloud = fbm(P.xz * .012 + float2(t * .0035, -t * .0017));
        col *= mix(float3(1),
                   mix(float3(.52, .61, .78), float3(1.16, 1., .84), smoothstep(.24f, .65f, cloud)),
                   smoothstep(95.625f, 97.6f, t) * (1. - smoothstep(129.6f, 131.25f, t)));
    }
    float haze = 1. - exp(-f.sun.w * D * (s == 4 ? .32 : s == 1 ? .16 : .80));
    col = mix(col, f.hor.rgb * f.hor.rgb, haze);
    return half4(half3(max(col, 0.) * f.key.w), half(tracking                         ? 3.0
                                                     : m == 23                        ? 1.75
                                                     : (m == 8 || m == 10 || m == 16) ? 0.
                                                                                      : 1.));
}
constexpr sampler sam(coord::normalized, address::clamp_to_edge, filter::linear);
fragment half4 blur(Raster in [[stage_in]], texture2d<half> src [[texture(0)]],
                    constant float4& data [[buffer(0)]]) {
    float2 uv = in.uv, o = data.xy;
    half3 c = src.sample(sam, uv).rgb * half(.20);
    c += half(.2) * (src.sample(sam, uv + o * 1.33).rgb + src.sample(sam, uv - o * 1.33).rgb);
    c += half(.14) * (src.sample(sam, uv + o * 3.23).rgb + src.sample(sam, uv - o * 3.23).rgb);
    c += half(.06) * (src.sample(sam, uv + o * 5.2).rgb + src.sample(sam, uv - o * 5.2).rgb);
    if (data.z > 0.)
        c = max(c - half(.68), half3(0));
    return half4(c, 1);
}
float3 rayPoint(float2 px, depth2d<float> depth, float scale) {
    px = clamp(px, float2(.5), float2(1919.5, 1079.5));
    float z = .0018 / max(1e-7f, depth.read(uint2(px)));
    return float3((px - float2(960., 540.)) * scale, 1.) * z;
}
// Half-resolution ambient obscurance in view space. At silhouettes choose the depth
// derivative that stays on the same surface. The shadow volume also lights room dust.
fragment half4 illumination(Raster in [[stage_in]], constant Frame& f [[buffer(0)]],
                            depth2d<float> depth [[texture(0)]],
                            depth2d<float> shadowZ [[texture(1)]]) {
    float2 xy = 2. * floor(in.pos.xy) + .5;
    float pixel = f.eye.w / 540.;
    float3 p = rayPoint(xy, depth, pixel);
    if (p.z > 1500)
        return half4(1, 0, 0, 0);
    float2 h = float2(1, 0), v = h.yx;
    float3 r = rayPoint(xy + h, depth, pixel) - p, l = p - rayPoint(xy - h, depth, pixel),
           d = rayPoint(xy + v, depth, pixel) - p, u = p - rayPoint(xy - v, depth, pixel);
    float3 n = normalize(cross(abs(u.z) < abs(d.z) ? u : d, abs(l.z) < abs(r.z) ? l : r) +
                         float3(0, 0, -1e-20f));
    float z = p.z;
    float ao = 0.;
    float rad = clamp(z * f.eye.w * .108f, .003f, 4.f);
    float2 cs = float2(.833, .553);
    float phi = 6.283 * fract(.06711056 * xy.x + .00583715 * xy.y);
    cs = float2(cos(phi), sin(phi));
    for (int k = 0; k < 20; k++) {
        float rr = (float(k) + 1.) * .05;
        float2 q = xy + round(cs * (1.22 + rr * rr * min(60.f, rad / (pixel * z))));
        float3 dp = rayPoint(q, depth, pixel) - p;
        float dd = max(1e-15f, dot(dp, dp));
        ao += saturate(dot(n, dp) * rsqrt(dd) - .065) * saturate(1 - dd / (rad * rad));
        cs = float2(-.737369 * cs.x - .67549 * cs.y, .67549 * cs.x - .737369 * cs.y);
    }
    float air = 0;
    if (f.params.y == 2 && f.params.x < 48.75) {
        float3 end = f.right.xyz * p.x - f.up.xyz * p.y + f.fwd.xyz * p.z;
        float3 a = sunspace(f.eye.xyz, f), b = sunspace(f.eye.xyz + end, f);
        float jitter = hash(xy);
        for (int k = 0; k < 24; k++) {
            float3 q = mix(a, b, (k + jitter) / 24.);
            float2 uv = q.xy * float2(.5, -.5) + .5;
            float inside = saturate(7. - 7. * max(abs(q.x), abs(q.y)));
            air += inside * shadowZ.sample_compare(shadowSampler, uv, q.z - .00008);
        }
        air *= min(2.7f, z) * .0056 * (1. - smoothstep(47.7f, 48.75f, f.params.x));
    }
    return half4(half(exp(-ao * .166)), half(air), half(z), 1);
}

float ink(float x) {
    return smoothstep(.38f, .48f, x);
}
float band(float a, float b, float t) {
    return smoothstep(a, a + .62f, t) * (1. - smoothstep(b - .62f, b, t));
}
fragment half4 finish(Raster in [[stage_in]], constant Frame& f [[buffer(0)]],
                      constant float& opening [[buffer(1)]], texture2d<half> inside [[texture(4)]],
                      texture2d<half> scene [[texture(0)]], texture2d<half> glow [[texture(1)]],
                      texture2d<half> halo [[texture(2)]], depth2d<float> depth [[texture(3)]],
                      texture2d<half> ambient [[texture(8)]],
                      texture2d_array<half> pigment [[texture(9)]]) {
    float2 uv = in.uv, px = in.pos.xy;
    float3 c = float3(scene.sample(sam, uv).rgb);
    float3 bloom = float3(glow.sample(sam, uv).rgb) + float3(halo.sample(sam, uv).rgb);
    float t = f.params.x, s = f.params.y;
    float grain = hash(px + fract(t) * 311.) - .5;
    float z = depth.read(uint2(px));
    float ed = 0;
    float dist = .0018 / max(1e-8, z);
    float2 indirect = float2(0.);
    float total = .0001;
    for (int k = 0; k < 9; k++) {
        float2 d = float2(float(k % 3) - 1., float(k / 3) - 1.);
        float3 ao = float3(ambient.sample(sam, uv + d / float2(960, 540)).rgb);
        float w = 1.f / (.52 + abs(ao.z - dist) * 56. / dist + dot(d, d) * .13);
        indirect += ao.xy * w;
        total += w;
        if (s == 3 && k < 4) {
            float a = depth.read(uint2(clamp(px + d * 2., float2(0), float2(1919, 1079))));
            ed += abs(a - z) / max(z, 1e-8f);
        }
    }
    indirect /= total;
    float tag = float(scene.sample(sam, uv).a);
    float occ = mix(1.f, indirect.x, saturate(tag));
    float focus = length(f.shadowC.xyz - f.eye.xyz);
    float lens = band(7.f, 11.9f, t) + band(21.f, 24.375f, t) + band(38.2f, 47.54f, t) +
                 band(48.38f, 58.125f, t) + band(142.1f, 146.28f, t);
    if (t >= 84.375 && t < 90.)
        lens = .385 * (1. - smoothstep(87.68f, 90.f, t));
    if (lens > 0.) {
        float radius = saturate(abs(focus / max(.001f, dist) - 1.) - .099) * 13. * lens;
        if (radius > .8) {
            float3 cp = c;
            for (int i = 1; i <= 13; i++) {
                float angle = float(i) * 2.39996;
                float2 d = float2(cos(angle), sin(angle)) * radius * sqrt(float(i) / 13.);
                cp += float3(scene.sample(sam, uv + d / float2(1920., 1080.)).rgb);
            }
            c = mix(c, cp / 14., saturate(radius - .8));
        }
    }
    // Velocity-shaped radial smear on the plunge, wheel push-in and low pass.
    float speed = 0;
    if (t >= 11.25 && t < 13.125)
        speed = .082 * pow(max(0.f, sin((t - 11.25) * 1.67552)), .6);
    if (t >= 33.75 && t < 37.5)
        speed = .021 * smoothstep(35.f, 37.42f, t);
    if (f.lastEye.w > 0.) {
        // Reconstruct the world point and project it through the preceding lens.
        float2 ndc = (uv - .5) * float2(3.5555556, -2) * f.eye.w;
        float3 rel = f.fwd.xyz + f.right.xyz * ndc.x + f.up.xyz * ndc.y;
        float3 old = rel * min(dist, 2800.f) + (f.eye.xyz - f.lastEye.xyz);
        float flight = smoothstep(1.81f, 2.53f, tag);
        if (t < 123.75)
            old.x -= flight * (t - f.lastForward.w) * 13.;
        float2 source = .5 + float2(.28125 * dot(f.lastRight.xyz, old), -.5 * dot(f.lastUp.xyz, old)) /
                                 (f.lastEye.w * max(.009f, dot(f.lastForward.xyz, old)));
        float2 delta = source - uv;
        float shutter = t < 103.125   ? 1.13
                        : t < 110.625 ? .74
                        : t < 116.25  ? .58
                        : t < 120     ? .94
                        : t < 123.75  ? .81
                                      : .9;
        float lim = mix(t < 103.125  ? 37.f
                        : t < 116.25 ? 17.f
                        : t < 123.75 ? 32.f
                                     : 28.f,
                        3.1f, flight);
        if (tag > 1.42 && tag < 2.)
            lim = 4.6;
        float len = length(delta * float2(1920, 1080));
        delta *= min(lim / max(.001f, len), shutter);
        if (len > 1.12) {
            float3 acc = c;
            float denom = 1.;
            for (int i = 0; i < 12; i++) {
                float u = (float(i) + .5 + grain * .74) / 12. - .39;
                float2 sUV = uv + delta * u;
                float4 tap = float4(scene.sample(sam, sUV));
                float w = (1. - abs(u) * .72) * (1. - smoothstep(.32f, 1.48f, abs(tap.w - tag)));
                acc += tap.rgb * w;
                denom += w;
            }
            c = acc / denom;
        }
    }
    if (speed > 0) {
        float2 dir = (uv - .5) * speed * smoothstep(.12f, .59f, length(uv - .5));
        float3 acc = c;
        for (int i = 1; i <= 9; i++)
            acc += float3(scene.sample(sam, uv + dir * ((i + grain) * .11)).rgb);
        c = acc * .1;
    }
    c *= pow(max(.24f, occ), s == 2 ? 1.34 : 1.06);
    c += float3(1, .56, .21) * indirect.y * .32;
    if (s == 3) {
        float3 natural = c + bloom * .245;
        float lum = dot(c, float3(.28, .62, .1));
        if (t < 77.3) {
            float2 xy = (uv - .5) * float2(3.5555556, -2) * f.eye.w;
            float3 ray = f.fwd.xyz + xy.x * f.right.xyz + xy.y * f.up.xyz;
            float2 angle = float2(.26 + .04 * sin(t * 1.2), .149);
            float2 dr = ray.xz - angle * ray.y;
            float shaft = 0;
            for (int i = 0; i < 9; i++) {
                float4 o = f.shafts[i];
                float3 dp = o.xyz - f.eye.xyz;
                float2 v = dp.xz - angle * dp.y;
                float u = dot(dr, v) / max(dot(dr, dr), .0001f);
                float delta = dp.y - ray.y * u;
                float r = o.w + delta * .019;
                if (u > .0 && u < dist + .35 && delta > -.35) {
                    float dd = length(dr * u - v) / max(.01f, r);
                    shaft +=
                        saturate(1.06 - dd) * (.72 + .32 * hash(float2(i, 23))) * saturate(u * .18);
                }
            }
            lum += shaft * .74 * (1. - smoothstep(75.3f, 77.3f, t));
        }
        float2 stroke = px * float2(.0014, .0021);
        float2 fbr = float2(pigment.sample(tileSampler, stroke, 5).rg);
        float hatching = (fbr.g - .44) * 1.6;
        float ridges = .9 * noise(px * .039) + .58 * noise(px * .009) + hatching;
        float angle = floor(noise(px * .0024) * 5.) * 1.25664;
        float lines = sin(dot(px, float2(cos(angle), sin(angle))) * 1.04 + 5. * ridges);
        float score = sin(px.y * 1.25 + px.x * .51 + 3. * ridges);
        float tone = sqrt(max(lum, 0.f)) * 1.11 + .087 * lines + .054 * score + hatching * .45 +
                     (noise(px * .37) - .5) * .105;
        float3 dark = float3(.025, .076, .158), paper = float3(1., .899, .728);
        float bleach = smoothstep(75.2f, 77.86f, t);
        dark = mix(dark, float3(.034, .134, .36), bleach);
        paper = mix(paper, float3(1., .986, .932), bleach);
        tone *= 1. + .09 * bleach;
        float red = step(.038, c.r) * step(c.g * 2.1, c.r) * step(c.b * 1.68, c.r);
        float shade = ink(tone) * .49 + ink(tone + .147) * .16 + ink(tone - .184) * .35;
        float warm = saturate(.14 + sqrt(c.r) * .99 + .082 * lines + .059 * score + hatching * .56);
        c = mix(dark, paper, shade);
        c = mix(c, mix(dark, float3(.985, .168, .045), warm), red);
        c = mix(c, dark, smoothstep(.035f, .34f, ed) * .55);
        c += .082 * (noise(px * .34) - .5) + .038 * grain + hatching * .26;
        if (t >= 75.48 && dist > 1500.) {
            // Preserve the torn-paper edge where the last inked cloth sweeps up into sunlight.
            float3 sky = float3(scene.sample(sam, uv).rgb);
            float layer = smoothstep(.23f, .84f, sky.g + .043 * lines + .11 * hatching);
            float3 cobalt =
                mix(float3(.028, .18, .46), float3(.13, .43, .80), saturate(.41 + sky.b * .28));
            c = mix(c, mix(cobalt, paper, layer) + .089 * lines + .096 * grain,
                    smoothstep(75.48f, 77.36f, t));
        }
        c += float3(.56, .36, .22) * saturate(lum - .53) * (1. - smoothstep(75.f, 77.f, t));
        if (t > 78.7) {
            float3 film = natural * (2.51 * natural + .03) / (natural * (2.43 * natural + .59) + .14);
            c = mix(c, pow(saturate(film), float3(.45455)), smoothstep(78.7f, 80.625f, t));
        }
    } else {
        float backing = s == 4 ? .245 : (s == 1 ? .32 : s == 2 ? .16 : .088);
        c += bloom * backing;
        if (t > 23.845 && t < 24.375) {
            float fade = smoothstep(23.845f, 24.368f, t);
            float far = smoothstep(.32f, .76f, dist);
            c = mix(c, float3(.005, .011, .024), fade * far);
        }
        if (s == 0)
            c *= mix(float3(1.13, 1.068, 1.026), float3(1), smoothstep(23.83f, 24.375f, t));
        if (s == 4 && t > 98 && t < 127.5)
            c *= mix(float3(1), float3(1.04, .96, .87), band(98.f, 127.5f, t));
        if (s == 1)
            c += float3(.004, .014, .029) * (.40 + .23 * sin(px.y * 2.7));
        if (s == 4) {
            if (t >= 80.625 && t < 84.375) {
                c -= bloom * .139 * smoothstep(80.625f, 81.4f, t);
            }
            float sunZ = dot(f.sun.xyz, f.fwd.xyz);
            if (sunZ > .01) {
                float2 sp =
                    float2(dot(f.sun.xyz, f.right.xyz), -dot(f.sun.xyz, f.up.xyz)) / (f.eye.w * sunZ);
                float2 xy = (uv - .5) * float2(3.55556, 2.);
                float2 lightUV = sp / float2(3.55556, 2.) + .5;
                float clear = 0.;
                for (int k = 0; k < 10; k++) {
                    float2 disk = float2(cos(2.4 * k), sin(2.4 * k)) * sqrt(.1 * k) * float2(17, 17);
                    float zz = depth.read(uint2(
                        clamp(lightUV * float2(1920, 1080) + disk, float2(0), float2(1919, 1079))));
                    clear += .1 * (1. - smoothstep(0.f, .000085f, zz));
                }
                float visibility = saturate(1.5 - length(sp) * .77) * (.24 + .76 * clear);
                float3 flare = float3(1, .64, .25) *
                               (.16 * exp(-2. * distance(sp, xy)) + .14 * exp(-12. * abs(xy.y - sp.y)));
                for (int k = 1; k < 5; k++) {
                    float q = length(xy - sp * (1. - k * .48));
                    flare += float3(.052, .112, .12) * saturate(1.1 - q * float(12 - k)) * .24;
                }
                float2 q = xy - sp;
                float star = pow(max(0.f, cos(7. * atan2(q.y, q.x))), 26.) * .32 * exp(-7. * length(q));
                if (t >= 80.625 && t < 84.375) {
                    float2 d = q * .5;
                    if (dist > 1500.) {
                        float disc = 1. - smoothstep(.095f, .109f, length(d));
                        c += disc * float3(3., 3., 3.);
                    }
                    float rad = length(d);
                    float angle = atan2(d.y, d.x);
                    float spoke = pow(saturate(.5 + .5 * cos(16. * angle + .36)), 11.);
                    float flame = exp(-12.1 * rad);
                    float arc = length((xy + .666 * sp - float2(.04, .417)) * .5);
                    float ghost = exp(-96. * abs(arc - .113));
                    float vis = .008 + .992 * clear;
                    c += vis * float3(1., .459, .142) *
                         (.46 * exp(-5.9 * rad) + 2.06 * flame + 2.64 * spoke * flame);
                    c += vis * float3(1., .813, .48) *
                         (.168 * exp(-65. * abs(d.y) - 5. * abs(d.x)) + .12 * spoke * exp(-5.4 * rad));
                    c += vis *
                         (float3(.137, .043, .011) * ghost + float3(.12, .031, .069) * exp(-19. * arc));

                    if (dist > 1500.) {
                        float ring = 1. - smoothstep(.102f, .129f, rad);
                        c += float3(6., 6., 6.) * ring;
                    }
                    c += float3(1., .83, .59) * exp(-8. * rad) * .27 * vis;
                } else
                    c += (flare + float3(1, .72, .42) * star) * visibility;
            }
            if (t > 82.36 && t < 82.8)
                c += float3(.12, .043, .014) * smoothstep(82.36f, 82.5f, t) *
                     (1. - smoothstep(82.5f, 82.8f, t));
            c *= 1.01;
            c += float3(.009, .007, .003);
            c = mix(float3(dot(c, float3(.3, .6, .1))), c, 1.17);
        }
        if (s == 2)
            c *= float3(1.29, 1.065, .96);
        c = max(c, 0.);
        c = (c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14);
        c = pow(saturate(c), float3(.45455));
        if (s == 0)
            c = mix(float3(dot(c, float3(.26, .6, .14))), c, 1.067);
        if (s == 4)
            c = mix(c, float3(.92, .96, 1) * c, .18);
        if (s == 1)
            c = mix(c, float3(dot(c, float3(.26, .6, .14))), .34 * smoothstep(26.f, 30.f, t));
        c = c * .995 + .006;
        c += grain * (s == 1 ? .068 : .026);
    }
    float2 q = uv - .5;
    c *= 1. - dot(q, q) * (s == 2 ? .65 : .42);
    // Register the two faces of the shared screw under the same neutral light.
    if (abs(t - 37.5) < .55) {
        float light = dot(c, float3(.25, .6, .15)) * (s == 1 ? .84 : 1.81);
        light = mix(light, .073 + .326 * smoothstep(.109f, .282f, light),
                    1. - smoothstep(.04f, .197f, abs(t - 37.5)));
        c = mix(c, light * float3(1.09, .97, .78), 1. - smoothstep(.055f, .54f, abs(t - 37.5)));
    }
    if (opening > 0.) {
        float x = smoothstep(0.f, 1.f, opening);
        float2 coord = uv;
        float coverage;
        if (t < 58.125) {
            // Anisotropic fray growing around the needle's point of contact.
            float2 p = q * float2(1.77778, 1.26);
            float a = atan2(p.y, p.x);
            float r = length(p) * (.97 + .047 * sin(13. * a) + .026 * sin(127. * a));
            float d = r - 1.31 * x * x;
            coverage = 1. - smoothstep(-.026f, .018f, d);
            c += float3(.79, .31, .065) * exp(-82. * abs(d)) * x;
            coord = .5 + q * (.53 + .47 * x);
        } else if (t < 60.) {
            // Only rays past the geometry of the thread and its loose fibres
            // can see the courtyard. The last millimetres clear the rim.
            coverage = max(smoothstep(.77f, .89f, dist) * smoothstep(.0f, .59f, opening),
                           smoothstep(.89f, 1.f, opening));
        } else {
            float3 p = f.shafts[8].xyz - f.eye.xyz;
            float z = dot(p, f.fwd.xyz);
            float2 center =
                .5 + float2(.28125 * dot(p, f.right.xyz), -.5 * dot(p, f.up.xyz)) / (f.eye.w * z);
            float2 d = (uv - center) * float2(1.77778, 1.);
            float radius = .0165 / (2. * z * f.eye.w);
            float r = length(d) / radius;
            coverage = (1. - smoothstep(.89f, 1.04f, r)) * smoothstep(0.f, .23f, opening);
            float magnify = 1. - smoothstep(.25f, 1.22f, radius);
            coord = .5 + mix(q, (uv - center) * (.48 + .11 * r * r) / radius, magnify);
        }
        c = mix(c, float3(inside.sample(sam, coord).rgb), coverage);
    }
    c *= 1. - smoothstep(149.66f, 150.f, t);
    return half4(half3(c), 1);
}

// Rebuild a 1536² colour atlas and a second atlas holding tangent-normal XY,
// occlusion and roughness. The small source images contain only low frequencies.
kernel void materials(texture2d_array<float, access::sample> coarse [[texture(0)]],
                      texture2d_array<float, access::write> albedo [[texture(1)]],
                      texture2d_array<float, access::write> detail [[texture(2)]],
                      uint3 p [[thread_position_in_grid]]) {
    constexpr sampler wrap(coord::normalized, address::repeat, filter::linear);
    constexpr float2 ar[8] = {{.98, .87}, {.78, .86}, {.92, .81}, {.95, .73},
                              {.77, .66}, {.58, .81}, {.53, .81}, {.98, .85}};
    constexpr float groove[8] = {.036, .093, .036, .036, .054, .052, .096, .035};
    constexpr float tint[8] = {.042, .058, .038, .031, .037, .053, .051, .033};
    uint j = p.z;
    float2 pos = float2(p.xy) + .5;
    float2 uv = pos / float(albedo.get_width()), dx = float2(1. / 512., 0.);
    float3 c = coarse.sample(wrap, uv, j, level(0.)).rgb;
    float3 a = coarse.sample(wrap, uv - dx, j, level(0.)).rgb;
    float3 b = coarse.sample(wrap, uv + dx, j, level(0.)).rgb;
    float3 u = coarse.sample(wrap, uv - dx.yx, j, level(0.)).rgb;
    float3 v = coarse.sample(wrap, uv + dx.yx, j, level(0.)).rgb;
    float3 ridge = c - (a + b + u + v) * .25;
    float2 dirt = pos + float2(63, 139) * j;
    float grain = hash(dirt) - .5;
    float pores = noise(dirt * .5) - .5;
    float height = grain * 1.48 + pores * 1.2;
    float2 normal = float2(a.g - b.g, v.g - u.g) * .83;
    if (j == 3) {
        float fibre = noise(dirt * float2(.037, .57)) - .5;
        height += fibre * 2.6;
        normal.y += fibre * .17;
    } else if (j == 4 || j == 5) {
        float2 yarn = sin(uv * 6.283185 * float2(350., 389.) + pores * .4);
        float twill = sin((uv.x + uv.y) * 6.283185 * 254. + pores * .7);
        height += j == 4 ? yarn.x * yarn.y * 1.36 : twill * .71;
        normal += yarn * .078;
    } else if (j == 0 || j == 1 || j == 7) {
        height -= 1.75 * smoothstep(.31, .48, pores);
    } else if (j == 6) {
        height += .64 * (noise(dirt * float2(.35, .18)) - .5);
    }
    normal += groove[j] * float2(grain * 2.18, (hash(dirt.yx) - .5) * 2.18);
    float2 surface = ar[j] + float2(ridge.g * .62 + height * .028, -height * .032);
    albedo.write(float4(saturate(c + ridge * .56 + height * tint[j]), 1.), p.xy, j);
    detail.write(float4(saturate(normal + .5), saturate(surface)), p.xy, j);
}
