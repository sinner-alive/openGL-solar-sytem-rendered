#pragma once 

#include<glad/glad.h>
#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>

enum MOVEMENT {
    FASTFORWARD ,
    FORWARD ,
    BACKWARD ,
    UPWARD ,
    DOWNWARD ,
    LEFT ,
    RIGHT ,
};

const float PITCH = 0.0F ;
const float YAW = -90.0F ;
const float SPEED = 1.0f ;
const float ZOOM = 45.0f ;
const float SENSITIVITY = 0.02f ;

class Camera {
    public :
    glm::vec3 Position ;
    glm::vec3 Up ;
    glm::vec3 Right ;
    glm::vec3 Front ;
    glm::vec3 WorldUp ;

    float Yaw ;
    float Pitch ;
    float Speed ;
    float Zoom ;
    float Sensitivity ;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = YAW, float pitch = PITCH, glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f), float speed = SPEED, float sensitivity = SENSITIVITY, float zoom = ZOOM){
        Position = position;
        WorldUp = glm::vec3(0.0f , 1.0f , 0.0f);
        Up = up ;
        Yaw = yaw;
        Pitch = pitch;
        Front = front;
        Speed = speed;
        Sensitivity = sensitivity;
        Zoom = zoom;
        updateCamera();
    }
    glm::mat4 getViewMatrix(){
        return glm::lookAt(Position , Position + Front , Up) ;
    }
    void ProcessKeyboard(MOVEMENT direction , float deltaTime , bool fastForward) {
        if(isTopView) return ;
        float velocity = Speed * deltaTime ;
        float strafeVelocity = velocity * 2.0f ;
        float fastVelocity = velocity * 50.0f ;
        if(fastForward) strafeVelocity = fastVelocity ;
        if(direction == FORWARD){
            Position += Front * strafeVelocity ;
        }
        if(direction == BACKWARD){
            Position -= Front * strafeVelocity ;
        }
        if(direction == LEFT){
            Position -= Right * strafeVelocity ;
        }
        if(direction == RIGHT){
            Position += Right * strafeVelocity ;
        }
        if(direction == UPWARD){
            Position += glm::vec3(0.0f , strafeVelocity+velocity , 0.0f) ;
        }
        if(direction== DOWNWARD){
            Position -= glm::vec3(0.0f ,strafeVelocity+velocity , 0.0f) ;
        }
        if(direction == FASTFORWARD){
            Position += Front*fastVelocity ;
        }
    }
    void processMouseZoom(float yoffset){
        // if(isTopView) return ;
        Zoom -= yoffset ;
        if(Zoom < 1.0f){
            Zoom = 1.0f ;
        }
        if(Zoom > 45.0f){
            Zoom = 45.0f ;
        }

    }
    void processCameraMovement(float xoffset , float yoffset){
        if(isTopView) return ;
        xoffset *= Sensitivity ;
        yoffset *= Sensitivity ;
        Yaw += xoffset ;
        Pitch += yoffset ;
        if(Pitch > 89.0f){
            Pitch = 89.0f ;
        }
        if(Pitch < -89.0f){
            Pitch = -89.0f ;
        }
        updateCamera() ;
    }
    void viewTop (){
        if(!isTopView){
            savedPosition = Position ;
            savedYaw = Yaw ;
            savedPitch = Pitch ;
            isTopView = true ;

            Position = glm::vec3(200.0f , 800.0f , 0.0f) ;
            Yaw = -90.0f ;
            Pitch = -90.0f ;
            Front = glm::vec3(0.0f , -1.0f , 0.0f) ;
            Right = glm::vec3(1.0f , 0.0f , 0.0f) ;
            Up = glm::vec3(0.0f , 0.0f , -1.0f) ;
        }
        else {
            isTopView = false ;

            Position = savedPosition ;
            Yaw = savedYaw ;
            Pitch = savedPitch ;
            updateCamera() ;
        }
    }
    private :
    bool isTopView = false ;
    glm::vec3 savedPosition = glm::vec3(0.0f) ;
    float savedYaw = 0.0f ;
    float savedPitch = 0.0f ;

    void updateCamera(){
        glm::vec3 front ;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front) ;
        Right = glm::cross(Front , WorldUp) ;
        if(glm::length(Right) < 0.0001f)
            Right = glm::vec3(1.0f , 0.0f , 0.0f) ;
        else
            Right = glm::normalize(Right) ;
        Up = glm::cross(Right , Front) ;
    }
};