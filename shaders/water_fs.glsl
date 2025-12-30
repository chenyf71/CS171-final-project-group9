#version 330 core
out vec4 FragColor;

in float Height;

void main()
{
    // 简单的基于高度的颜色混合
    // 越高越亮(浪尖)，越低越深
    vec3 deepColor=vec3(0.,.2,.5);
    vec3 shallowColor=vec3(0.,.6,.9);
    
    float t=clamp(Height*1.5+.5,0.,1.);
    vec3 color=mix(deepColor,shallowColor,t);
    
    FragColor=vec4(color,1.);
}