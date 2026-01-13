#version 330 core
out vec4 FragColor;

in float Height;
in vec3 Normal;
in vec3 WorldPos;

uniform vec3 viewPos;
uniform samplerCube skybox;
uniform sampler2D normalMap;
uniform float time;

// 光照方向 (模拟太阳)
const vec3 lightDir=normalize(vec3(.5,1.,.5));

void main()
{
    vec3 viewDir=normalize(viewPos-WorldPos);
    vec2 uv=WorldPos.xz*.1;
    
    // 采样两层法线贴图形成交错移动效果
    vec3 n1=texture(normalMap,uv+vec2(time*.03,time*.03)).rgb*2.-1.;
    vec3 n2=texture(normalMap,uv*.5-vec2(time*.02,time*.04)).rgb*2.-1.;
    
    // 混合法线贴图
    vec3 textureNormal=normalize(n1+n2);
    
    // 混合几何法线 (Normal) 和 纹理法线 (textureNormal)
    // 映射关系：Tex.x -> World.x | Tex.y -> World.z | Tex.z -> World.y (Up)
    
    float strength=.3;// 扰动强度
    vec3 finalNormal=normalize(vec3(
            Normal.x+textureNormal.x*strength,
            Normal.y+textureNormal.z*strength,// 甚至可以忽略 z 扰动，或者加到 y 上
            Normal.z+textureNormal.y*strength// 贴图的 y (Green) 对应世界的 z
        ));
        
        // 菲涅尔效应 (Fresnel)
        float cosTheta=clamp(dot(viewDir,finalNormal),0.,1.);
        // R0 是垂直观察时的反射率，水大约是 0.02
        float R0=.02;
        float fresnel=R0+(1.-R0)*pow(1.-cosTheta,5.);
        
        // 颜色计算
        
        // 水体基础色 (基于高度做一点渐变，增加体积感)
        vec3 deepWater=vec3(0.,.05,.1);
        vec3 shallowWater=vec3(0.,.25,.35);
        float heightFactor=smoothstep(-1.,1.,Height);
        vec3 refractionColor=mix(deepWater,shallowWater,heightFactor);
        
        // 天空反射
        vec3 R=reflect(-viewDir,finalNormal);
        vec3 reflectionColor=texture(skybox,R).rgb;
        
        // 混合 (反射 + 折射)
        vec3 finalColor=mix(refractionColor,reflectionColor,fresnel);
        
        // 高光
        vec3 halfwayDir=normalize(lightDir+viewDir);
        float spec=pow(max(dot(finalNormal,halfwayDir),0.),256.);
        // 阳光通常是暖白色
        finalColor+=vec3(1.,.9,.8)*spec*.8;
        
        // 简单的 Distance Fog (让远处的水融入背景)
        float dist=length(viewPos-WorldPos);
        float fogFactor=exp(-dist*.005);
        fogFactor=clamp(fogFactor,0.,1.);
        
        FragColor=vec4(finalColor,1.);// 水通常不透明，或者设为 0.9
    }