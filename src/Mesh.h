#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include <cstddef>

struct Vertex { glm::vec3 position{}; glm::vec2 uv{}; glm::vec3 normal{0,1,0}; };
struct Mesh {
    GLuint vao=0,vbo=0,ebo=0;
    GLsizei indexCount=0;
    void upload(const std::vector<Vertex>& v,const std::vector<unsigned int>& idx) {
        indexCount=(GLsizei)idx.size();
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glGenBuffers(1,&ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo); glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*sizeof(unsigned int),idx.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,position));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,normal));
        glBindVertexArray(0);
    }
    void draw() const { glBindVertexArray(vao); glDrawElements(GL_TRIANGLES,indexCount,GL_UNSIGNED_INT,nullptr); glBindVertexArray(0); }
};
inline bool loadOBJ(const std::string& path, Mesh& mesh) {
    std::ifstream in(path); if(!in){ std::cerr<<"Cannot open OBJ: "<<path<<"\n"; return false; }
    std::vector<glm::vec3> p,n; std::vector<glm::vec2> t;
    std::vector<Vertex> out; std::vector<unsigned int> indices;
    std::unordered_map<std::string,unsigned int> cache;
    std::string line;
    while(std::getline(in,line)){
        std::istringstream ss(line); std::string tag; ss>>tag;
        if(tag=="v"){ glm::vec3 x; ss>>x.x>>x.y>>x.z; p.push_back(x); }
        else if(tag=="vt"){ glm::vec2 x; ss>>x.x>>x.y; t.push_back(x); }
        else if(tag=="vn"){ glm::vec3 x; ss>>x.x>>x.y>>x.z; n.push_back(glm::normalize(x)); }
        else if(tag=="f"){
            std::vector<unsigned int> face; std::string tok;
            while(ss>>tok){
                auto it=cache.find(tok);
                if(it!=cache.end()){ face.push_back(it->second); continue; }
                int pi=0,ti=0,ni=0; char slash;
                std::stringstream fs(tok); fs>>pi;
                if(fs.peek()=='/'){fs>>slash; if(fs.peek()!='/') fs>>ti; if(fs.peek()=='/'){fs>>slash; fs>>ni;}}
                auto fix=[](int i,size_t count)->int{return i>0?i-1:(i<0?(int)count+i:-1);};
                pi=fix(pi,p.size()); ti=fix(ti,t.size()); ni=fix(ni,n.size());
                if(pi<0 || pi>=(int)p.size()) continue;
                Vertex v; v.position=p[pi]; if(ti>=0&&ti<(int)t.size()) v.uv=t[ti]; if(ni>=0&&ni<(int)n.size()) v.normal=n[ni];
                unsigned int id=(unsigned int)out.size(); out.push_back(v); cache[tok]=id; face.push_back(id);
            }
            for(size_t k=1;k+1<face.size();++k){ indices.push_back(face[0]);indices.push_back(face[k]);indices.push_back(face[k+1]); }
        }
    }
    if(out.empty()||indices.empty()){std::cerr<<"OBJ has no faces: "<<path<<"\n";return false;}
    // Fill absent normals using accumulated face normals.
    std::vector<glm::vec3> sums(out.size(),glm::vec3(0));
    for(size_t i=0;i<indices.size();i+=3){
        auto a=indices[i],b=indices[i+1],c=indices[i+2];
        glm::vec3 fn=glm::cross(out[b].position-out[a].position,out[c].position-out[a].position);
        sums[a]+=fn;sums[b]+=fn;sums[c]+=fn;
    }
    for(size_t i=0;i<out.size();++i) if(glm::length(out[i].normal)<0.01f) out[i].normal=glm::normalize(sums[i]);
    mesh.upload(out,indices); return true;
}
