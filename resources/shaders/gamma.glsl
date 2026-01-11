// sRGB <-> Linear helpers (IEC 61966-2-1)
vec3 srgb_to_linear(vec3 c) {
    bvec3 cutoff = lessThanEqual(c, vec3(0.04045));
    vec3 low  = c / 12.92;
    vec3 high = pow((c + 0.055) / 1.055, vec3(2.4));
    return mix(high, low, vec3(cutoff));
}

vec3 linear_to_srgb(vec3 c) {
    bvec3 cutoff = lessThanEqual(c, vec3(0.0031308));
    vec3 low  = c * 12.92;
    vec3 high = 1.055 * pow(max(c, vec3(0.0)), vec3(1.0/2.4)) - 0.055;
    return clamp(mix(high, low, vec3(cutoff)), 0.0, 1.0);
}

float saturate(float x) { return clamp(x, 0.0, 1.0); }

float tonemap_3pt_luma(float x, float in_black, float out_black, float in_mid, float out_mid, float in_white, float out_white, float toe, float shoulder) {
    x = max(x, 0.0);

    float lo = saturate((x - in_black) / max(in_mid - in_black, 1e-6));
    float hi = saturate((x - in_mid) / max(in_white - in_mid, 1e-6));

    float y_lo = out_black + (out_mid - out_black) * pow(lo, max(toe, 1e-6));
    float y_hi = out_mid + (out_white - out_mid) * (1.0 - pow(1.0 - hi, max(shoulder, 1e-6)));

    return (x <= in_mid) ? y_lo : y_hi;
}

vec3 tonemap_3pt(vec3 c, float in_black, float out_black, float in_mid, float out_mid, float in_white, float out_white, float toe, float shoulder) {
    float luma = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float l2 = tonemap_3pt_luma(luma, in_black, out_black, in_mid, out_mid, in_white, out_white, toe, shoulder);

    float s = l2 / max(luma, 1e-6);
    return max(c * s, vec3(0.0));
}

vec3 levels_srgb(vec3 c, float black_level, float white_level, float gamma) {
    vec3 x = clamp((c - vec3(black_level)) / max(vec3(white_level - black_level), vec3(1e-6)), 0.0, 1.0);
    return pow(x, vec3(gamma));
}

vec4 finalize_image(vec3 c, float a) {
    vec3 srgb = linear_to_srgb(c);
    srgb = levels_srgb(srgb, 0.03, 0.9, 1.0);
    return vec4(srgb, a);
    // return vec4(linear_to_srgb(c), a);
}
