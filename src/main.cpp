#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <array>
#include <cstdio>
#include "Mesh.h"
#include "Shader.h"
#include "Texture.h"

struct Camera{
    glm::vec3 pos{0,3.8f,12};float yaw=-90.f,pitch=-10.f;
    glm::vec3 front()const{return glm::normalize(glm::vec3(cos(glm::radians(yaw))*cos(glm::radians(pitch)),sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch))));}
};
Camera camera;bool firstMouse=true;double lastX=640,lastY=360;
void mouse(GLFWwindow*,double x,double y){if(firstMouse){lastX=x;lastY=y;firstMouse=false;}float dx=float(x-lastX),dy=float(lastY-y);lastX=x;lastY=y;camera.yaw+=dx*.1f;camera.pitch=glm::clamp(camera.pitch+dy*.1f,-88.f,88.f);}
struct LightCPU{int type;glm::vec3 position,direction,ambient,diffuse,specular,attenuation;float cutoff,exponent;bool enabled=true;};
// Return true only on the frame a key transitions from released to pressed.
bool keyPressed(GLFWwindow* w, int key) {
    static std::array<bool, GLFW_KEY_LAST + 1> wasDown{};
    const bool down = glfwGetKey(w, key) == GLFW_PRESS;
    const bool pressed = down && !wasDown[static_cast<size_t>(key)];
    wasDown[static_cast<size_t>(key)] = down;
    return pressed;
}
void process(GLFWwindow* w,float dt,std::vector<LightCPU>& lights,int& selected){
    float s=5.f*dt;glm::vec3 f=camera.front(),r=glm::normalize(glm::cross(f,glm::vec3(0,1,0)));
    if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS)camera.pos+=f*s;
    if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS)camera.pos-=f*s;
    if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS)camera.pos-=r*s;
    if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS)camera.pos+=r*s;
    if(glfwGetKey(w,GLFW_KEY_SPACE)==GLFW_PRESS)camera.pos.y+=s;
    if(glfwGetKey(w,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS)camera.pos.y-=s;
    // 1/2/3 select AND toggle the corresponding light, making the change visible.
    const int lightKeys[3]={GLFW_KEY_1,GLFW_KEY_2,GLFW_KEY_3};
    for(int i=0;i<3;++i) {
        if(keyPressed(w,lightKeys[i])) {
            selected=i;
            lights[i].enabled=!lights[i].enabled;
        }
    }
    auto& L=lights[selected];
    if(glfwGetKey(w,GLFW_KEY_I)==GLFW_PRESS){L.diffuse=glm::min(L.diffuse+glm::vec3(dt),glm::vec3(5));L.specular=glm::min(L.specular+glm::vec3(dt),glm::vec3(5));}
    if(glfwGetKey(w,GLFW_KEY_K)==GLFW_PRESS){L.diffuse=glm::max(L.diffuse-glm::vec3(dt),glm::vec3(0));L.specular=glm::max(L.specular-glm::vec3(dt),glm::vec3(0));}
    if(glfwGetKey(w,GLFW_KEY_LEFT)==GLFW_PRESS)L.position.x-=s;
    if(glfwGetKey(w,GLFW_KEY_RIGHT)==GLFW_PRESS)L.position.x+=s;
    if(glfwGetKey(w,GLFW_KEY_UP)==GLFW_PRESS)L.position.z-=s;
    if(glfwGetKey(w,GLFW_KEY_DOWN)==GLFW_PRESS)L.position.z+=s;
    if(glfwGetKey(w,GLFW_KEY_J)==GLFW_PRESS)L.direction.x-=dt;
    if(glfwGetKey(w,GLFW_KEY_L)==GLFW_PRESS)L.direction.x+=dt;
    if(glfwGetKey(w,GLFW_KEY_N)==GLFW_PRESS)L.direction.z-=dt;
    if(glfwGetKey(w,GLFW_KEY_M)==GLFW_PRESS)L.direction.z+=dt;
    if(glm::length(L.direction)>0.001f)L.direction=glm::normalize(L.direction);
    // U/O always adjust the spotlight (light #3), regardless of selection.
    // Larger cosine cutoff = narrower cone; smaller cutoff = wider cone.
    if(glfwGetKey(w,GLFW_KEY_U)==GLFW_PRESS)lights[2].cutoff=glm::min(lights[2].cutoff+dt*.3f,.995f);
    if(glfwGetKey(w,GLFW_KEY_O)==GLFW_PRESS)lights[2].cutoff=glm::max(lights[2].cutoff-dt*.3f,.2f);
}
void setLight(GLuint p,int i,const LightCPU& L){
    std::string b="lights["+std::to_string(i)+"].";
    glUniform1i(glGetUniformLocation(p,(b+"type").c_str()),L.type);
    setVec3(p,(b+"position").c_str(),L.position);setVec3(p,(b+"direction").c_str(),L.direction);
    setVec3(p,(b+"ambient").c_str(),L.ambient);setVec3(p,(b+"diffuse").c_str(),L.diffuse);
    setVec3(p,(b+"specular").c_str(),L.specular);setVec3(p,(b+"attenuation").c_str(),L.attenuation);
    setFloat(p,(b+"cutoffCos").c_str(),L.cutoff);setFloat(p,(b+"exponent").c_str(),L.exponent);
    setInt(p,(b+"enabled").c_str(),L.enabled?1:0);
}
int main(){
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* w=glfwCreateWindow(1280,720,"Lab 14 - Three Light Types / Five Shading Models",nullptr,nullptr);
    if(!w){glfwTerminate();return 1;}glfwMakeContextCurrent(w);glfwSetCursorPosCallback(w,mouse);glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){std::cerr<<"GLAD init failed\n";return 1;}
    glEnable(GL_DEPTH_TEST);
    const std::vector<std::string> names={"faceted_cube","crystal_octahedron","pyramid","twisted_torus","spiral_column"};
    std::vector<Mesh> meshes(names.size());std::vector<GLuint> textures(names.size());
    for(size_t i=0;i<names.size();++i){
        if(!loadOBJ(std::string(ASSET_DIR)+"/models/"+names[i]+".obj",meshes[i]))return 2;
        textures[i]=loadPPM(std::string(ASSET_DIR)+"/textures/pattern_"+std::to_string(i+1)+".ppm");
    }
    GLuint program = 0;
    try {
        program = makeProgram(std::string(SHADER_DIR) + "/lighting.vert",
                              std::string(SHADER_DIR) + "/lighting.frag");
    } catch (const std::exception& e) {
        std::cerr << "Shader initialization error: " << e.what() << '\n';
        glfwTerminate();
        return 3;
    }
    std::vector<LightCPU> lights={
      {0,{-3,4,3},{0,-1,0},{.10f,.08f,.06f},{1.6f,1.25f,1.0f},{1,1,1},{1,.09f,.032f},.90f,12.f,true},
      {1,{0,0,0},{-.4f,-1.f,-.25f},{.035f,.04f,.07f},{.45f,.52f,.72f},{.25f,.3f,.45f},{1,0,0},.90f,1.f,true},
      {2,{3,5,2},{-.35f,-1.f,-.35f},{.02f,.02f,.02f},{1.4f,.9f,.55f},{1,.8f,.55f},{1,.07f,.025f},glm::cos(glm::radians(22.f)),18.f,true}
    };
    const glm::vec3 positions[5]={{-4.2f,0,0},{-2.1f,0,-1.2f},{0,0,0},{2.1f,0,-1.2f},{4.2f,0,0}};
    const float scales[5]={.95f,.95f,1.05f,.85f,.95f};
    const int models[5]={0,1,2,3,4};
    const glm::vec3 colors[5]={{1,1,1},{1,.9f,.8f},{.9f,1,.95f},{1,1,1},{1,1,1}};
    double prev=glfwGetTime();int selected=0;
    while(!glfwWindowShouldClose(w)){
        double now=glfwGetTime();float dt=float(now-prev);prev=now;process(w,dt,lights,selected);
        const char* lightNames[3]={"Point", "Directional", "Spot"};
        char title[256];
        std::snprintf(title,sizeof(title),"Lab 14 | Selected: %s (%s) | Point:%s Directional:%s Spot:%s | Spot cutoff: %.3f",
            lightNames[selected],lights[selected].enabled?"ON":"OFF",
            lights[0].enabled?"ON":"OFF",lights[1].enabled?"ON":"OFF",lights[2].enabled?"ON":"OFF",lights[2].cutoff);
        glfwSetWindowTitle(w,title);
        int width,height;glfwGetFramebufferSize(w,&width,&height);glViewport(0,0,width,height);
        glClearColor(.055f,.065f,.085f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(program);
        glm::mat4 view=glm::lookAt(camera.pos,camera.pos+camera.front(),glm::vec3(0,1,0));
        glm::mat4 projection=glm::perspective(glm::radians(52.f),float(width)/float(height),.1f,100.f);
        setMat4(program,"view",view);setMat4(program,"projection",projection);setVec3(program,"viewPosition",camera.pos);
        for(int i=0;i<3;++i)setLight(program,i,lights[i]);
        setInt(program,"surfaceTexture",0);setFloat(program,"shininess",40.f);
        for(size_t i=0;i<meshes.size();++i){
            glm::mat4 m=glm::translate(glm::mat4(1),positions[i]);
            m=glm::rotate(m,float(now)*(.25f+.08f*i),glm::normalize(glm::vec3(.3f,1.f,.2f)));
            m=glm::scale(m,glm::vec3(scales[i]));
            setMat4(program,"model",m);setInt(program,"shadingModel",models[i]);setVec3(program,"materialColor",colors[i]);
            glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,textures[i]);meshes[i].draw();
        }
        glfwSwapBuffers(w);glfwPollEvents();
    }
    glfwTerminate();return 0;
}
