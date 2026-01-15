#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int uPacketCount;
uniform samplerBuffer uWavePackets;

const float PI = 3.14159265359;
const float PI_2 = 6.28318530718;
const float INV_12_PI = 0.0265258238; // 1 / (12 * PI)

out float Height;
out vec3 Normal;
out vec3 WorldPos;

vec3 calculateWaveHeightAndGradient(vec2 samplePos) {
    float totalHeight = 0.0;
    vec2 totalGrad = vec2(0.0);

    for(int i = 0; i < uPacketCount; i++) {
        int baseIndex = i * 2;
        vec4 data0 = texelFetch(uWavePackets, baseIndex + 0);
        vec4 data1 = texelFetch(uWavePackets, baseIndex + 1);

        vec2 pint = data0.xy;
        vec2 dir = data0.zw;
        float amplitude = data1.x;
        float k = data1.y;
        float phase_drift = data1.z;
        float dist_travel_min = data1.w;

        // Optimization: Precompute inverse wavelengths derived from k
        // inv_wavelength_6 = 1 / (6 * wavelength) = k / (12 * PI)
        float inv_wavelength_6 = k * INV_12_PI;
        float inv_wavelength_3 = inv_wavelength_6 * 2.0;

        vec2 diff = samplePos - pint;
        float dist_travel = length(diff);

        float u = (dist_travel - dist_travel_min) * inv_wavelength_3;
        if(u < 0.0 || u > 1.0)
            continue;

        float dist_tangential = diff.x * dir.y - diff.y * dir.x;
        float v = dist_tangential * inv_wavelength_6 + 0.5;
        if(v < 0.0 || v > 1.0)
            continue;

        float angle_u = PI_2 * u;
        float angle_v = PI_2 * v;

        float su = sin(angle_u);
        float cu = cos(angle_u);
        float sv = sin(angle_v);
        float cv = cos(angle_v);

        float term_u = 1.0 - cu;
        float term_v = 1.0 - cv;

        // phi_viz = (term_u * term_v) / 4.0
        float phi_viz = 0.25 * term_u * term_v;

        float phase = k * (dist_travel - phase_drift);
        float s_phase = sin(phase);
        float c_phase = cos(phase);

        // 累加高度
        totalHeight += amplitude * phi_viz * c_phase;

        // 计算梯度
        float dphi_du = 0.5 * PI * su * term_v;
        float dphi_dv = 0.5 * PI * term_u * sv;

        vec2 grad_dist_travel = diff / dist_travel;
        vec2 grad_u = grad_dist_travel * inv_wavelength_3;

        vec2 grad_dist_tangential = vec2(dir.y, -dir.x);
        vec2 grad_v = grad_dist_tangential * inv_wavelength_6;

        vec2 grad_phi_viz = dphi_du * grad_u + dphi_dv * grad_v;
        vec2 grad_phase = k * grad_dist_travel;

        totalGrad += amplitude * (grad_phi_viz * c_phase - phi_viz * s_phase * grad_phase);
    }

    return vec3(totalGrad, totalHeight);
}

void main() {
    vec3 worldPos = (model * vec4(aPos, 1.)).xyz;

    vec3 heightAndGradient = calculateWaveHeightAndGradient(worldPos.xz);
    float h_center = heightAndGradient.z;
    vec3 normal = normalize(vec3(-heightAndGradient.x, 1.0, -heightAndGradient.y));

    // 3. 输出
    Height = h_center;
    Normal = normal;

    worldPos.y += h_center;
    WorldPos = worldPos;

    gl_Position = projection * view * vec4(worldPos, 1.);
}