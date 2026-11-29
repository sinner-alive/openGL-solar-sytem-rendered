#pragma once 

#include<iostream>
#include<glad/glad.h>
#include<fstream>
#include<sstream>
#include<string>
#include<stdexcept>


class Shader {
    public :

    unsigned int ID ;
    Shader(const std::string &fragShaderPath , const std::string &vertShaderPath){
        std::string fragShaderSource = loadFile(fragShaderPath) ;
        std::string vertShaderSource = loadFile(vertShaderPath) ;
        unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER , fragShaderSource) ;
        unsigned int vertexShader = compileShader(GL_VERTEX_SHADER , vertShaderSource) ;

        createProgram(fragmentShader , vertexShader) ;
    }
    std::string loadFile(const std::string &shaderPath){
        std::ifstream File(shaderPath) ;
        if(!File.is_open()){
            std::cout<<"ERROR : The path to shader is wrong \n" ;
            return "";
        }
        std::stringstream buffer ;
        buffer << File.rdbuf() ;
        return buffer.str() ;
    }
    unsigned int compileShader(unsigned int shaderType , std::string &shaderSource){
        unsigned int currentShader ;
        currentShader = glCreateShader(shaderType) ;
        const char *shaderSource_Char = shaderSource.c_str() ;
        glShaderSource(currentShader , 1 , &shaderSource_Char , nullptr) ;
        glCompileShader(currentShader) ;
        int success ;
        char infolog[512] ;
        glGetShaderiv(currentShader , GL_COMPILE_STATUS , &success) ;
        if(!success){
            glGetShaderInfoLog(currentShader, 512 , nullptr , infolog) ;
            std::cout<<"ERROR : Shader failed to compile "<<infolog<<"\n" ;
            glDeleteShader(currentShader) ;
            return -1 ;
        }
        return currentShader ;
    }
    void createProgram(unsigned int &fragmentShader , unsigned int &vertexShader){
        ID = glCreateProgram() ;
        glAttachShader(ID , fragmentShader) ;
        glAttachShader(ID , vertexShader) ;
        glLinkProgram(ID) ;
        int success ;
        char infolog[512] ;
        glGetProgramiv(ID , GL_LINK_STATUS , &success) ;
        if(!success){
            glGetProgramInfoLog(ID , 512 , nullptr , infolog) ;
            std::cout<<"ERROR : Program Linking is failed "<<infolog<<"\n" ;
            glDeleteShader(fragmentShader) ;
            glDeleteShader(vertexShader) ;
            glDeleteProgram(ID) ;
            return ;
        }
        glDeleteShader(fragmentShader) ;
        glDeleteShader(vertexShader) ;
    }
    void useProgram(){
        glUseProgram(ID) ;
    }
    ~Shader(){
        glDeleteProgram(ID) ;
    }
} ;
