#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int uPacketCount;
uniform samplerBuffer uWavePackets; // Use Texture Buffer Object

const float PI = 3.14159265359;

out float Height;  // 传递高度给Fragment Shader用于着色

void main() {
    vec3 worldPos = (model * vec4(aPos, 1.)).xyz;

    vec2 samplePos = worldPos.xz;  // 采样点位置
    float totalHeight = 0.;

    for(int i = 0; i < uPacketCount; i++) {
        // Fetch packet data from TBO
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

        float wavelength = (2.0 * PI) / k;  // 由波数计算波长

        // 1. 圆环波坐标系转换（Fig. 5）

        // 计算传播方向 u 分量
        // 计算采样点到波包起点的距离
        float dist_travel_max = length((p1 + p2) / 2 - pint);
        float dist_travel_min = dist_travel_max - 3.0 * wavelength;
        float dist_travel = length(samplePos - pint);
        // 归一化到 [0, 1]
        float u = (dist_travel - dist_travel_min) / (dist_travel_max - dist_travel_min);
        if(u < 0. || u > 1.)
            continue;  // 跳过不在波包范围内的采样点

        // 计算切线方向 v 分量
        // 计算采样点到波包中心线（pint为起点，dir为方向）的最短距离
        vec2 l_center = normalize(dir);
        vec2 diff = samplePos - pint;
        float dist_tangential = diff.x * l_center.y - diff.y * l_center.x;
        // 从 [-3λ, 3λ] 归一化到 [0, 1]
        float v = (dist_tangential + 3.0 * wavelength) / (6.0 * wavelength);
        if(v < 0. || v > 1.)
            continue;  // 跳过不在波包范围内的采样点

        // 2. 计算高度贡献（Eq. 10）
        // 计算 φ(u, v)
        float phi_viz = ((1 - cos(2 * PI * u)) * (1 - cos(2 * PI * v))) / 4;  // Eq. 19

        // 计算余弦波部分
        float phase = k * (dist_travel - phase_drift);
        float cosWave = cos(phase);

        // Final. 累加高度贡献
        totalHeight += amplitude * phi_viz * cosWave;
    }

    worldPos.y += totalHeight;
    Height = totalHeight;

    gl_Position = projection * view * vec4(worldPos, 1.);
}
