#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// 定义波包结构体
struct WavePacket {
    vec2 p1;
    vec2 p2;
    vec2 dir;  // L_center direction
    vec2 pint;
    float amplitude;
    float wavelength;
    float k;  // 波数
    float phase_drift;
};

#define MAX_PACKETS 100
uniform int uPacketCount;
uniform WavePacket uPackets[MAX_PACKETS];

const float PI = 3.14159265359;

out float Height;  // 传递高度给Fragment Shader用于着色

void main() {
    vec3 worldPos = (model * vec4(aPos, 1.)).xyz;

    vec2 sample = worldPos.xz;  // 采样点位置
    float totalHeight = 0.;

    for(int i = 0; i < uPacketCount; i++) {
        // 1. 圆环波坐标系转换（Fig. 5）

        // 计算传播方向 u 分量
        // 计算采样点到波包起点的距离
        float dist_travel_max = length((uPackets[i].p1 + uPackets[i].p2) / 2 - uPackets[i].pint);
        float dist_travel_min = dist_travel_max - 3.0 * uPackets[i].wavelength;
        float dist_travel = length(sample - uPackets[i].pint);
        // 归一化到 [0, 1]
        float u = (dist_travel - dist_travel_min) / (dist_travel_max - dist_travel_min);
        if(u < 0. || u > 1.)
            continue;  // 跳过不在波包范围内的采样点

        // 计算切线方向 v 分量
        // 计算采样点到波包中心线（pint为起点，dir为方向）的最短距离
        vec2 l_center = normalize(uPackets[i].dir);
        vec2 diff = sample - uPackets[i].pint;
        float dist_tangential = diff.x * l_center.y - diff.y * l_center.x;
        // 从 [-3λ, 3λ] 归一化到 [0, 1]
        float v = (dist_tangential + 3.0 * uPackets[i].wavelength) / (6.0 * uPackets[i].wavelength);
        if(v < 0. || v > 1.)
            continue;  // 跳过不在波包范围内的采样点

        // 2. 计算高度贡献（Eq. 10）
        // 计算 φ(u, v)
        float phi_viz = ((1 - cos(2 * PI * u)) * (1 - cos(2 * PI * v))) / 4;  // Eq. 19

        // 计算余弦波部分
        float phase = uPackets[i].k * (dist_travel - uPackets[i].phase_drift);
        float cosWave = cos(phase);

        // Final. 累加高度贡献
        totalHeight += uPackets[i].amplitude * phi_viz * cosWave;
    }

    worldPos.y += totalHeight;
    Height = totalHeight;

    gl_Position = projection * view * vec4(worldPos, 1.);
}