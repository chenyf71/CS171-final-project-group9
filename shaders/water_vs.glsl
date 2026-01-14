#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int uPacketCount;
uniform samplerBuffer uWavePackets;

const float PI = 3.14159265359;

out float Height;
out vec3 Normal;
out vec3 WorldPos;

vec3 calculateWaveHeightAndGradient(vec2 samplePos) {
    float totalHeight = 0.0;
    vec2 totalGrad = vec2(0.0);

    for(int i = 0; i < uPacketCount; i++) {
        int baseIndex = i * 3;
        vec4 data0 = texelFetch(uWavePackets, baseIndex + 0);
        vec4 data1 = texelFetch(uWavePackets, baseIndex + 1);
        vec4 data2 = texelFetch(uWavePackets, baseIndex + 2);

        vec2 p1 = data0.xy;
        vec2 p2 = data0.zw;
        vec2 dir = data1.xy;
        vec2 pint = data1.zw;
        float amplitude = data2.x;
        float k = data2.y;
        float phase_drift = data2.z;

        float wavelength = (2.0 * PI) / k;
        float dist_travel_max = length((p1 + p2) * 0.5 - pint);
        float dist_travel_min = dist_travel_max - 3.0 * wavelength;
        vec2 diff = samplePos - pint;
        float dist_travel = length(diff);

        float u = (dist_travel - dist_travel_min) / (dist_travel_max - dist_travel_min);
        if(u < 0.0 || u > 1.0)
            continue;

        vec2 l_center = normalize(dir);
        float dist_tangential = diff.x * l_center.y - diff.y * l_center.x;
        float v = (dist_tangential + 3.0 * wavelength) / (6.0 * wavelength);
        if(v < 0.0 || v > 1.0)
            continue;

        float phi_viz = ((1.0 - cos(2.0 * PI * u)) * (1.0 - cos(2.0 * PI * v))) / 4.0;
        float phase = k * (dist_travel - phase_drift);
        float cosWave = cos(phase);

        // 累加高度
        totalHeight += amplitude * phi_viz * cosWave;

        // 计算梯度
        vec2 grad_dist_travel = diff / dist_travel;
        vec2 grad_u = grad_dist_travel / (dist_travel_max - dist_travel_min);
        vec2 grad_dist_tangential = vec2(l_center.y, -l_center.x);
        vec2 grad_v = grad_dist_tangential / (6.0 * wavelength);

        float dphi_du = 0.25 * 2.0 * PI * sin(2.0 * PI * u) * (1.0 - cos(2.0 * PI * v));
        float dphi_dv = 0.25 * (1.0 - cos(2.0 * PI * u)) * 2.0 * PI * sin(2.0 * PI * v);
        vec2 grad_phi_viz = dphi_du * grad_u + dphi_dv * grad_v;

        vec2 grad_phase = k * grad_dist_travel;

        totalGrad += amplitude * (grad_phi_viz * cosWave - phi_viz * sin(phase) * grad_phase);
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