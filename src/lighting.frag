#version 330 core
struct Light {
    int type;             // 0 point, 1 directional, 2 spot
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    vec3 attenuation;     // constant, linear, quadratic
    float cutoffCos;
    float exponent;
    bool enabled;
};
uniform Light lights[3];
uniform vec3 viewPosition;
uniform sampler2D surfaceTexture;
uniform int shadingModel; // 0 Phong, 1 Toon, 2 Minnaert, 3 Rim, 4 Gooch
uniform vec3 materialColor;
uniform float shininess;
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
out vec4 FragColor;

vec3 evaluateLight(Light L, vec3 N, vec3 V, vec3 albedo) {
    if(!L.enabled) return vec3(0.0);
    vec3 toLight;
    float attenuation=1.0;
    if(L.type==1) {
        toLight=normalize(-L.direction); // directional: direction rays travel
    } else {
        vec3 delta=L.position-FragPos;
        float dist=length(delta);
        toLight=normalize(delta);
        attenuation=1.0/(L.attenuation.x+L.attenuation.y*dist+L.attenuation.z*dist*dist);
        if(L.type==2) {
            float cone=dot(normalize(L.direction),normalize(FragPos-L.position));
            float spot=cone>L.cutoffCos?pow(max(cone,0.0),L.exponent):0.0;
            attenuation*=spot;
        }
    }
    float ndotl=max(dot(N,toLight),0.0);
    vec3 ambient=L.ambient*albedo*attenuation;
    if(shadingModel==1) {
        float band=ndotl<0.25?0.18:(ndotl<0.55?0.48:(ndotl<0.82?0.78:1.15));
        return ambient + L.diffuse*albedo*band*attenuation;
    }
    if(shadingModel==2) {
        float k=0.72;
        float d1=pow(max(ndotl,0.0),1.0+k);
        float d2=pow(max(1.0-max(dot(N,V),0.0),0.0),1.0-k);
        return ambient + L.diffuse*albedo*d1*d2*attenuation;
    }
    if(shadingModel==3) {
        vec3 R=reflect(-toLight,N);
        float spec=pow(max(dot(R,V),0.0),shininess);
        float rim=pow(1.0-max(dot(N,V),0.0),2.2);
        return ambient + L.diffuse*albedo*ndotl*attenuation
               + L.specular*spec*attenuation + vec3(0.35,0.08,0.22)*rim;
    }
    if(shadingModel==4) {
        vec3 cool=min(vec3(0.0,0.12,0.28)+0.35*albedo,vec3(1.0));
        vec3 warm=min(vec3(0.30,0.16,0.0)+0.35*albedo,vec3(1.0));
        return ambient + mix(cool,warm,ndotl)*L.diffuse*attenuation;
    }
    vec3 R=reflect(-toLight,N);
    float spec=pow(max(dot(R,V),0.0),shininess);
    return ambient + L.diffuse*albedo*ndotl*attenuation + L.specular*spec*attenuation;
}
void main(){
    vec3 N=normalize(Normal);
    vec3 V=normalize(viewPosition-FragPos);
    vec3 tex=texture(surfaceTexture,TexCoord).rgb;
    vec3 albedo=tex*materialColor;
    vec3 result=vec3(0.0);
    for(int i=0;i<3;++i) result+=evaluateLight(lights[i],N,V,albedo);
    FragColor=vec4(result,1.0);
}
