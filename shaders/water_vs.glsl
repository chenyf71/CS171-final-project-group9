#version 330 core
layout(location=0)in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int uPacketCount;
uniform samplerBuffer uWavePackets;

const float PI=3.14159265359;

out float Height;
out vec3 Normal;
out vec3 WorldPos;

float calculateWaveHeight(vec2 samplePos){
    float totalHeight=0.;
    
    for(int i=0;i<uPacketCount;i++){
        int baseIndex=i*3;
        vec4 data0=texelFetch(uWavePackets,baseIndex+0);
        vec4 data1=texelFetch(uWavePackets,baseIndex+1);
        vec4 data2=texelFetch(uWavePackets,baseIndex+2);
        
        vec2 p1=data0.xy;
        vec2 p2=data0.zw;
        vec2 dir=data1.xy;
        vec2 pint=data1.zw;
        float amplitude=data2.x;
        float k=data2.y;
        float phase_drift=data2.z;
        
        float wavelength=(2.*PI)/k;
        
        float dist_travel_max=length((p1+p2)/2.-pint);
        float dist_travel_min=dist_travel_max-3.*wavelength;
        float dist_travel=length(samplePos-pint);
        
        float u=(dist_travel-dist_travel_min)/(dist_travel_max-dist_travel_min);
        if(u<0.||u>1.)continue;
        
        vec2 l_center=normalize(dir);
        vec2 diff=samplePos-pint;
        float dist_tangential=diff.x*l_center.y-diff.y*l_center.x;
        
        float v=(dist_tangential+3.*wavelength)/(6.*wavelength);
        if(v<0.||v>1.)continue;
        
        float phi_viz=((1.-cos(2.*PI*u))*(1.-cos(2.*PI*v)))/4.;
        float phase=k*(dist_travel-phase_drift);
        float cosWave=cos(phase);
        
        totalHeight+=amplitude*phi_viz*cosWave;
    }
    return totalHeight;
}

void main(){
    vec3 worldPos=(model*vec4(aPos,1.)).xyz;
    
    float h_center=calculateWaveHeight(worldPos.xz);
    
    float offset=.1;
    float h_right=calculateWaveHeight(worldPos.xz+vec2(offset,0.));
    float h_down=calculateWaveHeight(worldPos.xz+vec2(0.,offset));
    
    vec3 normal=normalize(vec3(
            h_center-h_right,
            offset,
            h_center-h_down
        ));
        
        // 3. 输出
        Height=h_center;
        Normal=normal;
        
        worldPos.y+=h_center;
        WorldPos=worldPos;
        
        gl_Position=projection*view*vec4(worldPos,1.);
    }