#version 330 core
layout(location=0)in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// 定义波包结构体
struct WavePacket{
    vec2 pos;
    vec2 dir;
    float amplitude;
    float wavelength;
    float phase;
    float envelope_size;
};

#define MAX_PACKETS 100
uniform int uPacketCount;
uniform WavePacket uPackets[MAX_PACKETS];

const float PI=3.14159265359;

out float Height;// 传递高度给Fragment Shader用于着色

void main()
{
    vec3 worldPos=(model*vec4(aPos,1.)).xyz;
    
    float totalHeight=0.;
    
    // --- 论文公式 (7) 实现 ---
    for(int i=0;i<uPacketCount;i++){
        vec2 diff=worldPos.xz-uPackets[i].pos;
        
        // 计算高斯包络
        float dist2=dot(diff,diff);
        float sigma2=uPackets[i].envelope_size*uPackets[i].envelope_size;
        
        // 优化: 如果距离太远，直接跳过 (高斯值接近0)
        if(dist2>9.*sigma2)continue;
        
        float envelope=exp(-dist2/(2.*sigma2));
        
        // 计算余弦波部分
        // x_hat (dist_parallel) = (x - x_j) dot d_j
        float dist_parallel=dot(diff,uPackets[i].dir);
        float k=2.*PI/uPackets[i].wavelength;
        
        float cosWave=cos(k*dist_parallel-uPackets[i].phase);
        
        totalHeight+=uPackets[i].amplitude*envelope*cosWave;
    }
    
    worldPos.y+=totalHeight;
    Height=totalHeight;
    
    gl_Position=projection*view*vec4(worldPos,1.);
}