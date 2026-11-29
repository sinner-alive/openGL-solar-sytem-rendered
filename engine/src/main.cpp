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


//^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ callback fucntions ^^^^^^^^^^^^^^^^^^
void setWindowSize(GLFWwindow* window , int width , int height){
    glViewport(0 , 0 , width , height) ;
}

// initialise the camera 
Camera *camera = new Camera(glm::vec3(0.0f , 0.0f , 20.0f)) ;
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
    // hold left shift: every direction key moves at fast speed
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
} ;
const objectDef objects[] = {
    {"mercury" , 0.38710 , 0.383f} ,   //   4,879 km
    {"venus"   , 0.72333 , 0.950f} ,   //  12,104 km
    {"earth"   , 1.00000 , 1.000f} ,   //  12,742 km
    {"mars"    , 1.52371 , 0.532f} ,   //   6,779 km
    {"jupiter" , 5.20288 , 10.97f} ,   // 139,820 km
    {"saturn"  , 9.53667 , 9.14f}  ,   // 116,460 km
    {"uranus"  , 19.1892 , 3.98f}  ,   //  50,724 km
    {"neptune" , 30.0699 , 3.87f}  ,   //  49,244 km
    {"moon"    , 0.00257 , 0.2727f}, // 384,400 km from Earth (not Sun); 1,737.4 km / 6,371 km
    // {"blackhole", 1.688e9,       1880.0f} // sagitarious is vermuch light years ahead
} ;

// planet struct 
struct spaceBody {
    Model *model ;
    Object *object ;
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

    //^^^^^^^^^^^^^^^^^ call back fucntions 
    glfwSetFramebufferSizeCallback(window, setWindowSize);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    //^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^


    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0 , 0 , fbWidth , fbHeight) ;



    // creating shader for sun and Planets ;
    Shader *sunShader = new Shader("shaders/sunfrag.glsl" , "shaders/sunvert.glsl") ;
    Shader *planetShader = new Shader("shaders/planetfrag.glsl" , "shaders/planetvert.glsl") ;

    // load the sun (drawn on its own, exactly as before)
    Model *sun = new Model("../models/sun.glb") ;


    // the physics works in real metres and seconds, the scene does not, so convert at the boundary:
    //   1 AU of real orbit = 10 scene units -> earth at 10 units, mercury 3.87, neptune 300.7
    //   1 real second = 3.2 years          -> earth's 31.6 year orbit takes ~10 s on screen
    constexpr double EARTH_SUN_DISTANCE_M = 149597870700.0 ;
    constexpr double SCENE_UNITS_PER_METRE = 1.0 / EARTH_SUN_DISTANCE_M ;
    constexpr double ORBIT_SCALE = 10.0 ;
    constexpr double TIME_SCALE = 1.0e8 ;

    // real sizes can't all fit on screen (the sun is 109x earth), so compress them:
    //   displaySize = realRatio ^ 0.4  ->  sun 6.54, jupiter 2.61, earth 1.00
    // p = 1.0 would be true scale (unviewable), p -> 0 makes everything equal.
    constexpr float SIZE_COMPRESSION = 0.4f ;

    // the moon orbits the earth, so find where the earth sits in the table
    int earthIndex = -1 ;
    for(int i = 0 ; i < int(sizeof(objects) / sizeof(objects[0])) ; ++i)
        if(std::string(objects[i].name) == "earth") earthIndex = i ;

    // the real earth-moon distance (0.00257 AU) is only 0.0257 scene units, which
    // sits inside the drawn earth (radius 0.5). physics still uses that distance,
    // so the moon keeps its real 27.3 day period; only the drawing is blown up.
    constexpr double MOON_DISPLAY_DISTANCE = 2.0 ;   // scene units from earth
    constexpr double EARTH_MASS = 5.9722e24 ;        // kg

    std::vector<spaceBody> bodys ;
    for(auto &object : objects){
        spaceBody curr ;
        curr.model = new Model(std::string("../models/") + object.name + ".glb") ;
        curr.object = new Object() ;
        curr.sizeScale = std::pow(object.sizeScale , SIZE_COMPRESSION) ;

        if(std::string(object.name) == "moon"){
            curr.centerIndex = earthIndex ;
            // the moon's position is stored relative to the earth. physics keeps
            // the real distance (stretched by the same ORBIT_SCALE as the planets)
            // so it circles earth 13.4 times per earth year, like the real one.
            curr.pos = glm::dvec3(object.semiMajorAU * ORBIT_SCALE * EARTH_SUN_DISTANCE_M , 0.0 , 0.0) ;
            curr.object->initCircularVelocity(curr.pos , glm::dvec3(0.0) , EARTH_MASS) ;
            // drawing blows that distance up so the moon clears the earth mesh
            curr.displayScale = MOON_DISPLAY_DISTANCE / (object.semiMajorAU * ORBIT_SCALE) ;
        } else {
            curr.pos = glm::dvec3(object.semiMajorAU * ORBIT_SCALE * EARTH_SUN_DISTANCE_M , 0.0 , 0.0) ;
            curr.object->initCircularVelocity(curr.pos) ;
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

        /////////////////////////////////Entire sun position and view and sun shader using /////////////
        sunShader->useProgram();
        glm::mat4 sunModel = glm::mat4(1.0f) ;
        sunModel = glm::translate(sunModel , glm::vec3(0.0f , 0.0f , 0.0f)) ;
        sunModel = glm::scale(sunModel , glm::vec3(std::pow(109.3f , SIZE_COMPRESSION))) ;   // 109.3x earth, compressed -> 6.54

        glm::mat4 view = camera->getViewMatrix() ;
        glm::mat projection = glm::perspective(glm::radians(camera->Zoom), SCR_WIDTH / SCR_HEIGHT, 0.1f, 1000.0f) ;
        
        glUniformMatrix4fv(glGetUniformLocation(sunShader->ID, "model"), 1, GL_FALSE, glm::value_ptr(sunModel));
        glUniformMatrix4fv(glGetUniformLocation(sunShader->ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sunShader->ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        sun->Draw(*sunShader) ;

        ///////////////////////////////////////////////////////////////////////////////

        /////////////////////////////////Every planet /////////////////////
        planetShader->useProgram() ;
        glUniformMatrix4fv(glGetUniformLocation(planetShader->ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(planetShader->ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        for(spaceBody &p : bodys){
            // the moon circles earth in 27.3 days, only ~45 frames at this time
            // scale, so sub-step it to keep the orbit round instead of a polygon
            if(!paused){
                int steps = (p.centerIndex >= 0) ? 8 : 1 ;
                for(int s = 0 ; s < steps ; ++s)
                    p.pos = p.object->getRotationalPosition(p.pos , deltaTime * TIME_SCALE / steps) ;
            }

            glm::dvec3 worldPos = p.pos ;
            if(p.centerIndex >= 0) worldPos = bodys[p.centerIndex].pos + p.pos * p.displayScale ;   // moon -> earth
            glm::vec3 scenePos = glm::vec3(worldPos * SCENE_UNITS_PER_METRE) ;
            glm::mat4 planetModel = glm::mat4(1.0f) ;
            planetModel = glm::translate(planetModel , scenePos) ;
            planetModel = glm::scale(planetModel , glm::vec3(p.sizeScale)) ;
            planetModel = glm::rotate(planetModel , glm::radians(float(worldTime*40.0f)) , glm::vec3(0.0f , 1.0f , 0.0f)) ;
            glUniformMatrix4fv(glGetUniformLocation(planetShader->ID, "model"), 1, GL_FALSE, glm::value_ptr(planetModel));
            p.model->Draw(*planetShader) ;
        }



        glfwSwapBuffers(window) ;
        glfwPollEvents() ;
    }
    delete sunShader ;
    delete planetShader ;
    glfwDestroyWindow(window) ;
    glfwTerminate() ;
    return 0 ;
}
