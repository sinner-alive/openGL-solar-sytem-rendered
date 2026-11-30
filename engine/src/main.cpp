#include<iostream>
#include<vector>
#include<string>
#include<cmath>
#include<glad/glad.h>
#include<GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


#include<camera.hpp>
#include<shader.hpp>
#include<mesh.hpp>
#include<model.hpp>
#include<solar_physics.hpp>

const float SCR_WIDTH = 1920.0f ;
const float SCR_HEIGHT = 1080.0f ;

const std::string ASSETS = DIR_ASSETS ; 

//^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ callback fucntions ^^^^^^^^^^^^^^^^^^
void setWindowSize(GLFWwindow* window , int width , int height){
    glViewport(0 , 0 , width , height) ;
}

// initialise the camera 
Camera *camera = new Camera(glm::vec3(-140.0f, 89.0f, 270.0f) , glm::vec3(0.0f, 1.0f, 0.0f) , -33.0f , -3.0f);
float lastX = SCR_WIDTH / 2.0f ;
float lastY = SCR_HEIGHT / 2.0f ;
bool firstMouse = true ;

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if(firstMouse){
        lastX = xpos ;
        lastY = ypos ;
        firstMouse = false ;
    }
    float xoffset = xpos - lastX ;
    float yoffset = lastY - ypos ;
    lastX = xpos ;
    lastY = ypos ;
    camera->processCameraMovement(xoffset , yoffset) ;
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{   
    camera->processMouseZoom(yoffset) ;
}
//^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^


// get delta time 
static float deltaTime = 0.0f ;
float lastPixel = 0.0f ;

bool paused = false ;       // p toggles the simulation
double worldTime = 0.0 ;    // only advances while the world runs

double TIME_SCALE = 1.0e9 ; // scale the fps so that we can see rotation we multiply this with deltatime
constexpr double TIME_SCALE_MIN = 1.0e6 ;   // slow enough to follow the moon
constexpr double TIME_SCALE_MAX = 1.0e12 ;

void getKey(GLFWwindow *window){
    if(glfwGetKey(window , GLFW_KEY_ESCAPE) == GLFW_PRESS){
        std::cout<<"ESCAPE KEY IS PRESSED WINDOW CLOSE \n" ;
        glfwSetWindowShouldClose(window , 1) ;
    } ;
    // p: pause / resume the world (the camera still moves while paused)
    static bool pWasPressed = false ;
    bool pIsPressed = glfwGetKey(window , GLFW_KEY_P) == GLFW_PRESS ;
    if(pIsPressed && !pWasPressed){
        paused = !paused ;
        std::cout<<(paused ? "P is Pressed : PAUSED \n" : "P is Pressed : RESUMED \n") ;
    }
    pWasPressed = pIsPressed ;
    bool fastForward = glfwGetKey(window , GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ;
    if(glfwGetKey(window , GLFW_KEY_W)== GLFW_PRESS){
        camera->ProcessKeyboard(FORWARD , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_S)== GLFW_PRESS){
        camera->ProcessKeyboard(BACKWARD , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_A)== GLFW_PRESS){
        camera->ProcessKeyboard(LEFT , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_D)== GLFW_PRESS){
        camera->ProcessKeyboard(RIGHT , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_Q)== GLFW_PRESS){
        camera->ProcessKeyboard(UPWARD , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_E)== GLFW_PRESS){
        camera->ProcessKeyboard(DOWNWARD , deltaTime , fastForward) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_RIGHT_SHIFT)== GLFW_PRESS){
        camera->ProcessKeyboard(FASTFORWARD , deltaTime , true) ;
    } ;
    if(glfwGetKey(window , GLFW_KEY_UP) == GLFW_PRESS){
    TIME_SCALE = std::min(TIME_SCALE * (1.0 + 2.0 * deltaTime) , TIME_SCALE_MAX) ;   // about 2x every 0.35 s held
    }
    if(glfwGetKey(window , GLFW_KEY_DOWN) == GLFW_PRESS){
        TIME_SCALE = std::max(TIME_SCALE / (1.0 + 2.0 * deltaTime) , TIME_SCALE_MIN) ;
    }
    if(glfwGetKey(window , GLFW_KEY_R) == GLFW_PRESS){
        TIME_SCALE = 1.0e9 ;                                                              // reset
    }
    if(glfwGetKey(window , GLFW_KEY_RIGHT_SHIFT)== GLFW_PRESS){
        camera->ProcessKeyboard(FASTFORWARD , deltaTime , true) ;
    } ;
    static bool spaceWasPressed = false ;
    bool spaceIsPressed = glfwGetKey(window , GLFW_KEY_SPACE) == GLFW_PRESS ;
    if(spaceIsPressed && !spaceWasPressed){
        camera->viewTop() ;
    }
    spaceWasPressed = spaceIsPressed ;

}

    //real solar-system data, so the orbits AND the sizes keep their real ratios.
    //   semiMajorAU : real mean distance from the sun, in AU
    //   sizeScale   : real diameter / earth's diameter   (earth = 1.0)
struct objectDef {
    const char *name ;
    double semiMajorAU ;
    float  sizeScale ;
    long double mass ;
} ;
const objectDef objects[] = {
    {"blackhole", 0.0     , 1880.0f , 4.297e6L} ,        // centre
    {"sun"     , 20.0f , 109.3f  , 1.0L} ,             // 26,700 ly from the black hole
    {"mercury" , 0.38710 , 0.383f  , 1.660096e-7L} ,    //   4,879 km
    {"venus"   , 0.72333 , 0.950f  , 2.447825e-6L} ,    //  12,104 km
    {"earth"   , 1.00000 , 1.000f  , 3.003369e-6L} ,    //  12,742 km
    {"mars"    , 1.52371 , 0.532f  , 3.227106e-7L} ,    //   6,779 km
    {"jupiter" , 5.20288 , 10.97f  , 9.545889e-4L} ,    // 139,820 km
    {"saturn"  , 9.53667 , 9.14f   , 2.858134e-4L} ,    // 116,460 km
    {"uranus"  , 19.1892 , 3.98f   , 4.365602e-5L} ,    //  50,724 km
    {"neptune" , 30.0699 , 3.87f   , 5.150264e-5L} ,    //  49,244 km
    {"moon"    , 0.00257 , 0.2727f , 3.692230e-8L} ,    // 384,400 km from Earth
} ;

// const objectDef objects[] = {
//     {"blackhole", 0.0     , 1880.0f , 4.297e6L} ,        // centre
//     {"sun"     , 20.0f , 109.3f  , 1.0L} ,             // 26,700 ly from the black hole
//     {"mercury" , 20.38710 , 0.383f  , 1.660096e-7L} ,    //   4,879 km
//     {"venus"   , 20.72333 , 0.950f  , 2.447825e-6L} ,    //  12,104 km
//     {"earth"   , 21.00000 , 1.000f  , 3.003369e-6L} ,    //  12,742 km
//     {"mars"    , 21.52371 , 0.532f  , 3.227106e-7L} ,    //   6,779 km
//     {"jupiter" , 25.20288 , 10.97f  , 9.545889e-4L} ,    // 139,820 km
//     {"saturn"  , 29.53667 , 9.14f   , 2.858134e-4L} ,    // 116,460 km
//     {"uranus"  , 39.1892 , 3.98f   , 4.365602e-5L} ,    //  50,724 km
//     {"neptune" , 50.0699 , 3.87f   , 5.150264e-5L} ,    //  49,244 km
//     {"moon"    , 20.00257 , 0.2727f , 3.692230e-8L} ,    // 384,400 km from Earth
// } ;

// planet struct 
struct spaceBody {
    std::string entityName ;
    Model *model ;
    Object *object ;
    long double mass ;
    glm::dvec3 pos ;      // physics position in metres
    float sizeScale ;
    int centerIndex = -1 ;     // -1 = sun, otherwise index into bodys
    double displayScale = 1.0 ; // blow up the drawn orbit (moon only)
} ;


int main (){
    if(!glfwInit()){
        std::cout<<"ERROR : glfw failed in initialised \n" ;
        glfwTerminate() ;
        return -1 ;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR , 4) ;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR , 1) ;
    glfwWindowHint(GLFW_OPENGL_PROFILE , GLFW_OPENGL_CORE_PROFILE) ;
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT , GL_TRUE) ;

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH , SCR_HEIGHT , "solar system" , nullptr , nullptr) ;
    if(!window){
        std::cout<<"ERROR : failed to create window \n" ;
        glfwTerminate() ;
        return -1 ;
    }
    glfwMakeContextCurrent(window) ;

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout<<"ERROR : failed to Load OPENGL \n" ;
        glfwTerminate() ;
        return -1 ;
    }
    stbi_set_flip_vertically_on_load(true);
    glEnable(GL_DEPTH_TEST) ;
    glEnable(GL_BLEND) ;
    glBlendFunc(GL_SRC_ALPHA , GL_ONE_MINUS_SRC_ALPHA) ;

    //^^^^^^^^^^^^^^^^^ call back fucntions 
    glfwSetFramebufferSizeCallback(window, setWindowSize);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^


    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0 , 0 , fbWidth , fbHeight) ;



    // creating shader for all bodies ;
    Shader *planetShader = new Shader(ASSETS + "/shaders/planetfrag.glsl",
                                  ASSETS + "/shaders/planetvert.glsl");


    // the physics works in real metres and seconds, the scene does not, so convert at the boundary:
    //   1 AU of real orbit = 10 scene units -> earth at 10 units, mercury 3.87, neptune 300.7
    constexpr double ORBIT_SCALE = 20.0 ;
    

    //   displaySize = realRatio ^ 0.4  ->  sun 6.54, jupiter 2.61, earth 1.00
    constexpr float SIZE_COMPRESSION = 0.4f ;
    
    // store the earth , sun and black hole index for revolving them ;
    int earthIndex = -1 , sunIndex = -2 , blackholeIndex = -3 ;
    for(int i = 0 ; i < int(sizeof(objects) / sizeof(objects[0])) ; ++i){
        if(std::string(objects[i].name) == "earth") earthIndex = i ;
        if(std::string(objects[i].name) == "sun") sunIndex = i ;
        if(std::string(objects[i].name) == "blackhole") blackholeIndex = i ;
    }
    
    // the real earth-moon distance (0.00257 AU) is only 0.0257 scene units, which
    // sits inside the drawn earth (radius 0.5). physics still uses that distance,
    // so the moon keeps its real 27.3 day period; only the drawing is blown up.
    constexpr double MOON_DISPLAY_DISTANCE = 2.0 ;   // scene units from earth
    // constexpr double EARTH_MASS = 5.9722e24 ;        // kg
    // sun mass is already added in the solar_physics.hpp
    constexpr double sunPosition = 1.688e9 ;         // it is in AU 
    constexpr double EARTH_SUN_DISTANCE_M = 149597870700.0 ; // 1 AU = distance in meters 
    
    std::vector<spaceBody> bodys ;
    for(auto &object : objects){
        spaceBody curr ;
        curr.entityName = object.name ;
        curr.model = new Model(ASSETS + std::string("/../models/") + object.name + ".glb") ;
        curr.object = new Object() ;
        curr.sizeScale = std::pow(object.sizeScale , SIZE_COMPRESSION) ;
        curr.mass = object.mass ;

        if(std::string(object.name) == "blackhole"){
            curr.pos = glm::dvec3(0.0) ;
        }
        else if(std::string(object.name) == "moon"){
            curr.centerIndex = earthIndex ;
            // the moon's position is stored relative to the earth. physics keeps
            // the real distance (stretched by the same ORBIT_SCALE as the planets)
            // so it circles earth 13.4 times per earth year, like the real one.
            // fivite the earth mass with mass of Sun cause it will be multiplied in the solar_physics.cpp
            // static constexpr double sunMASS = 1.9885e30 ;
            curr.pos = glm::dvec3(object.semiMajorAU * ORBIT_SCALE * EARTH_SUN_DISTANCE_M , 0.0 , 0.0) ;
            curr.object->initCircularVelocity(curr.pos + bodys[earthIndex].pos , bodys[earthIndex].pos , objects[earthIndex].mass  , std::string(object.name)) ;
            // drawing blows that distance up so the moon clears the earth mesh
            curr.displayScale = MOON_DISPLAY_DISTANCE / (object.semiMajorAU * ORBIT_SCALE) ;
        }
        else if(std::string(object.name) == "sun"){
            curr.centerIndex = blackholeIndex ;
            curr.pos = glm::dvec3((object.semiMajorAU * EARTH_SUN_DISTANCE_M * sunPosition * ORBIT_SCALE) + 10.0 , 0.0 , 0.0) ;
            curr.object->initCircularVelocity(curr.pos , glm::dvec3(0.0) , objects[blackholeIndex].mass , std::string(object.name)) ;
        }
        else {
            curr.centerIndex = sunIndex ;
            curr.pos = glm::dvec3(object.semiMajorAU * ORBIT_SCALE * EARTH_SUN_DISTANCE_M  , 0.0 , 0.0) ;
            curr.object->initCircularVelocity(curr.pos + bodys[sunIndex].pos , bodys[sunIndex].pos , objects[sunIndex].mass , std::string(object.name)) ;
        }
        bodys.push_back(curr) ;
    }

    lastPixel = glfwGetTime() ;   // model loading must not become the first deltaTime


    while(!glfwWindowShouldClose(window)){
        float currentPixel = glfwGetTime() ;
        deltaTime = currentPixel - lastPixel ;
        lastPixel = currentPixel ;
        if(deltaTime > 0.05f) deltaTime = 0.05f ;   // a stalled frame must not throw the orbit off
        getKey(window) ;
        if(!paused) worldTime += deltaTime ;        // frozen while paused, no jump on resume
        glClearColor(0.02f , 0.02f , 0.05f , 1.0f) ;
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT) ;


        glm::mat4 view = camera->getViewMatrix() ;
        glm::mat projection = glm::perspective(glm::radians(camera->Zoom), SCR_WIDTH / SCR_HEIGHT, 0.1f, 1000.0f) ;


        /////////////////////////////////Every Bodies /////////////////////
        planetShader->useProgram() ;
        glUniformMatrix4fv(glGetUniformLocation(planetShader->ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(planetShader->ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        
        // the sun's real orbit is ~8e21 s long, so it gets its own time scale:
        // real orbital period / seconds you want one lap to take on screen
        constexpr double SUN_ORBIT_SECONDS = 15000.0 ;
        const double sunR = glm::length(bodys[sunIndex].pos) ;
        const double sunPeriod = 2.0 * 3.14159265358979 * std::sqrt(sunR * sunR * sunR / (Object::G * bodys[sunIndex].object->centralMass)) ;
        const double sunTimeScale = (sunPeriod / SUN_ORBIT_SECONDS) * (TIME_SCALE / 1.0e9) ;
        // glm::dvec3 sunNormalised = bodys[sunIndex].pos / sunPosition ;
        

        for(spaceBody &body : bodys){
            if(!paused && body.centerIndex >= 0 ){
                // get the current scale wheter it is a planet or sun 
                double currScale = (body.centerIndex == blackholeIndex) ? sunTimeScale : TIME_SCALE ;
                double totalDt = deltaTime * currScale ;
                double r = glm::length(body.pos) ;
                double period = (r > 0.0) ? (2.0 * 3.14159265358979 * std::sqrt((r * r * r) / (Object::G * body.object->centralMass))) : 0.0 ;
                int shifts = (period > 0.0) ? std::max(8 , std::min(32768 , int(std::ceil(totalDt / (period / 128.0))))) : 8 ;

                for(int i = 0 ; i < shifts ; i++){
                    if(body.entityName == "moon") {
                        body.pos = body.object->getRotationalPosition(body.pos + bodys[earthIndex].pos , totalDt / shifts , bodys[earthIndex].pos , bodys[earthIndex].mass) ;
                    }
                    else if(body.entityName == "sun") {
                        body.pos = body.object->getRotationalPosition(body.pos + bodys[blackholeIndex].pos , totalDt / shifts , bodys[blackholeIndex].pos , bodys[blackholeIndex].mass) ;
                    }
                    else if(body.entityName == "blackhole"){
                        body.pos = body.object->getRotationalPosition(body.pos , totalDt / shifts ) ;
                    }
                    else {
                        body.pos = body.object->getRotationalPosition(body.pos + bodys[sunIndex].pos , totalDt / shifts , bodys[sunIndex].pos , bodys[sunIndex].mass) ;
                    }

                    
                    // simple without relative 
                    // body.pos = body.object->getRotationalPosition(body.pos , totalDt / shifts ) ;
                    
                }
            }
            glm::dvec3 sunCalculatedNormalised = bodys[sunIndex].pos /sunPosition ;
            glm::dvec3 worldPosition(0.0) ;
            if(body.centerIndex == blackholeIndex)
            worldPosition = sunCalculatedNormalised ;
            else if(body.centerIndex == earthIndex)
            worldPosition = sunCalculatedNormalised + bodys[earthIndex].pos + body.pos * body.displayScale ;
            else if(body.centerIndex == sunIndex)
            worldPosition = sunCalculatedNormalised + body.pos ;
            glm::vec3 modelPOS = glm::vec3(worldPosition / EARTH_SUN_DISTANCE_M) ;
            
            // calculating the position of all body for testing 
            // std::cout<<body.entityName<<" Position : "<<modelPOS.x<<" "<<modelPOS.y<<" "<<modelPOS.z<<"\n" ;

            glm::mat4 model(1.0f) ;
            model = glm::translate(model , modelPOS) ;
            model = glm::scale(model , glm::vec3(body.sizeScale)) ;
            // if(!paused) 
            model = glm::rotate(model , glm::radians(float(glfwGetTime())*45.0f) , glm::vec3(0.0f , 1.0f , 0.0f)) ;
            glUniformMatrix4fv(glGetUniformLocation(planetShader->ID , "model") , 1 , GL_FALSE , glm::value_ptr(model)) ;
            body.model->Draw(*planetShader) ;
        }
        glfwSwapBuffers(window) ;
        glfwPollEvents() ;
    }
        delete planetShader ;
        glfwDestroyWindow(window) ;
        glfwTerminate() ;
        return 0 ;
}
