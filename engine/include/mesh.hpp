#pragma once 

#include <glad/glad.h> 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <shader.hpp>

#include <string>
#include <vector>
using namespace std;


struct Vertex {
    glm::vec3 Position ;
    glm::vec3 Normal ;
    glm::vec2 texture ;
};

struct Texture {
    unsigned int id ;
    string type ; // diffuse or specular texture 
    string path ;
};

class Mesh {
    public :
    vector<Vertex> vertices ;
    vector<unsigned int > indices ;
    vector<Texture> textures ;
    glm::vec4 diffuseColor ;
    glm::vec3 emissiveColor ;
    bool isPointCloud ;

    Mesh(vector<Vertex>vertices , vector<unsigned int> indices , vector<Texture> textures,
         glm::vec4 diffuseColor = glm::vec4(1.0f), glm::vec3 emissiveColor = glm::vec3(0.0f),
         bool isPointCloud = false){
        this->vertices = vertices ;
        this->indices =indices ;
        this->textures = textures ;
        this->diffuseColor = diffuseColor ;
        this->emissiveColor = emissiveColor ;
        this->isPointCloud = isPointCloud ;

        setUpMesh() ;
    }
    
    void Draw(Shader &shader) {
        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;
        unsigned int emissiveNr = 1;
        bool hasDiffuseTexture = false;
        bool hasEmissiveTexture = false;
        for(unsigned int i = 0; i < textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i); // activate proper texture unit before binding
            // retrieve texture number (the N in diffuse_textureN)
            string number;
            string name = textures[i].type;
            if(name == "texture_diffuse")
                number = std::to_string(diffuseNr++);
            else if(name == "texture_specular")
                number = std::to_string(specularNr++);
            else if(name == "texture_emissive")
                number = std::to_string(emissiveNr++);

            glUniform1i(glGetUniformLocation(shader.ID, (name + number).c_str()), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
            if(name == "texture_diffuse" && textures[i].id != 0)
                hasDiffuseTexture = true;
            if(name == "texture_emissive" && textures[i].id != 0)
                hasEmissiveTexture = true;
        }
        glUniform1i(glGetUniformLocation(shader.ID, "hasDiffuseTexture"), hasDiffuseTexture);
        glUniform1i(glGetUniformLocation(shader.ID, "hasEmissiveTexture"), hasEmissiveTexture);
        glUniform3f(glGetUniformLocation(shader.ID, "materialDiffuse"), diffuseColor.r, diffuseColor.g, diffuseColor.b);
        glUniform1f(glGetUniformLocation(shader.ID, "materialAlpha"), diffuseColor.a);
        glUniform3f(glGetUniformLocation(shader.ID, "materialEmissive"), emissiveColor.r, emissiveColor.g, emissiveColor.b);
        glActiveTexture(GL_TEXTURE0);

        // draw mesh
        glBindVertexArray(VAO);
        if(isPointCloud){
            if(!indices.empty())
                glDrawElements(GL_POINTS, indices.size(), GL_UNSIGNED_INT, 0);
            else
                glDrawArrays(GL_POINTS, 0, vertices.size());
        } else {
            glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        }
        glBindVertexArray(0);
    }  
    private :
    unsigned int VAO , VBO , EBO ;
    void setUpMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
    
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        if(!vertices.empty())
            glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);  

        if(!indices.empty()){
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), 
                        &indices[0], GL_STATIC_DRAW);
        }

        // vertex positions
        glEnableVertexAttribArray(0);	
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        // vertex normals
        glEnableVertexAttribArray(1);	
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        // vertex texture coords
        glEnableVertexAttribArray(2);	
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texture));

        glBindVertexArray(0);
    }  
} ;
