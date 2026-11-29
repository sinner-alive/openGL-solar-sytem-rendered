#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <string>
#include<iostream>

class Object {
public:
    static constexpr double G = 6.67430e-11 ;

    // sun mass (kg), the only mass that pulls in this model
    static constexpr double MASS = 1.9885e30 ;

    glm::dvec3 r{0.0 , 0.0 , 0.0} ;     // centre -> body, metres
    glm::dvec3 vel{0.0 , 0.0 , 0.0} ;   // m/s
    double centralMass = MASS ;         // what this body orbits (sun by default)
    bool initialized = false ;

    // call once: circular speed perpendicular to r
    void initCircularVelocity(const glm::dvec3 &startPos ,
                              const glm::dvec3 &sunPos = glm::dvec3(0.0) ,
                              long double mass = MASS , const std::string &name = ""){
        centralMass = mass * MASS  ;
        r = startPos - sunPos ;
        double rmag = glm::length(r) ;

        double speed = std::sqrt((G * centralMass) / rmag) ;
        if(rmag <= 0.0) speed = 0 ;
        else speed = std::sqrt((G * centralMass) / rmag) ;


        if(name == "sun") speed = 1000000000000.0 ;
        std::cout<<"SPEED FOR SUN IS CHANGED TO FAST TO VISUALISE\n" ;

        // std::cout<<" NAME :     "<<name<<" SPEED :     "<<speed<<" R mag : "<<rmag<<" Start Pos : "<<startPos.x<<" mass of the force body : "<<mass<<"\n" ;

        vel = glm::dvec3(0.0 , 0.0 , speed) ;
        initialized = true ;
    }

    // advance by deltaTime seconds, return the new position
    glm::dvec3 getRotationalPosition(const glm::dvec3 &currPos ,
                                     double deltaTime ,
                                     const glm::dvec3 &sunPos = glm::dvec3(0.0)){
        if(!initialized){
            initCircularVelocity(currPos , sunPos , MASS ) ;
        }

        r = currPos - sunPos ;
        double rmagSq = glm::dot(r , r) ;
        double rmag = std::sqrt(rmagSq) ;
        if(rmag <= 0.0 || deltaTime <= 0.0) return currPos ;

        // inward acceleration: a = -(G*M / r^3) * r
        glm::dvec3 acc = (-(G * centralMass) / (rmagSq * rmag)) * r ;

        // semi-implicit Euler
        vel += acc * deltaTime ;
        return currPos + vel * deltaTime ;
    }
} ;
