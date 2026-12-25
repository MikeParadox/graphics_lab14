#pragma once
#include <glad/glad.h>
#include <fstream>
#include <string>
#include <vector>
#include <iostream>
inline GLuint loadPPM(const std::string& path){
 std::ifstream f(path,std::ios::binary);if(!f){std::cerr<<"Cannot open texture "<<path<<"\n";return 0;}
 std::string magic;int w=0,h=0,maxv=0;f>>magic>>w>>h>>maxv;f.get();
 if(magic!="P6"||w<=0||h<=0){std::cerr<<"Expected binary P6 PPM: "<<path<<"\n";return 0;}
 std::vector<unsigned char> data((size_t)w*h*3);f.read((char*)data.data(),(std::streamsize)data.size());
 GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,data.data());glGenerateMipmap(GL_TEXTURE_2D);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glBindTexture(GL_TEXTURE_2D,0);return id;
}
