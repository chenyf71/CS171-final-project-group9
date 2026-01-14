#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

// 纹理采样器
uniform sampler2D texture_diffuse;
// 相机位置 (用于计算高光)
uniform vec3 viewPos;

const vec3 lightDir = normalize(vec3(0.5, 1.0, 0.5)); 
const vec3 lightColor = vec3(1.0, 0.95, 0.9); // 暖阳光色

void main()
{
    // 1. 采样纹理颜色
    vec4 texColor = texture(texture_diffuse, TexCoord);
    if(texColor.a < 0.1) discard;

    // 2. 环境光 (Ambient) - 稍微调亮一点，防止背光面太黑
    float ambientStrength = 0.5;
    vec3 ambient = ambientStrength * lightColor;
  
    // 3. 漫反射 (Diffuse)
    vec3 norm = normalize(Normal);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    // 4. 高光 (Specular) - 让物体看起来有质感
    float specularStrength = 0.5;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);  
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32); // 32是反光度
    vec3 specular = specularStrength * spec * lightColor;  

    // 5. 合成
    // 纹理颜色 * (环境光 + 漫反射) + 高光 (高光通常是白色的叠加)
    vec3 result = (ambient + diffuse) * texColor.rgb + specular;
    
    FragColor = vec4(result, 1.0);
}