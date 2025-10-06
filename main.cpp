#include <iostream>
#include <thread>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <quadtree.h>
#include <vector>
#include <cmath>
#include <time.h>


const double PI = 3.1415926;
const float z = 0.0f; 

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos; 
layout (location = 1) in vec2 instancePos; 

uniform mat4 model;

void main(){
    gl_Position = model * vec4(aPos + instancePos, 0.0, 1.0);
}
)";

//separate un-instanced vertexShader
const char* vertexBoxShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos; 

uniform mat4 model;

void main(){
    gl_Position = model * vec4(aPos, 0.0, 1.0);
}
)";


const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor; 

void main(){
    FragColor = vec4(1.0, 1.0, 1.0, 1.0); 
}
)";

unsigned int compileShader(unsigned int type, const char* source){
    unsigned int shader = glCreateShader(type);
    glShaderSource (shader, 1, &source, nullptr);
    glCompileShader(shader);
    return shader;
}

unsigned int createShaderProgram(){
    unsigned int vertex = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fragment = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

unsigned int createBoxShaderProgram(){
    unsigned int vertex = compileShader(GL_VERTEX_SHADER, vertexBoxShaderSource);
    unsigned int fragment = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

unsigned int createCircle(unsigned int& VAO, float radius = 0.001f, int segments = 64) {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    vertices.push_back(0.0f);
    vertices.push_back(0.0f);

    for (int i = 0; i <= segments; i++) {
        float theta = 2.0f * M_PI * float(i) / float(segments);
        float x = radius * cosf(theta);
        float y = radius * sinf(theta);
        vertices.push_back(x);
        vertices.push_back(y);
    }

    for (int i = 1; i <= segments; i++) {
        indices.push_back(0);        // center
        indices.push_back(i);        // current vertex
        indices.push_back(i + 1);    // next vertex
    }
   
    unsigned int VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return static_cast<int>(indices.size());   
}

void drawCircle(unsigned int VAO, int indexCount, int instanceCount) {
    glBindVertexArray(VAO);
    glDrawElementsInstanced(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0, instanceCount);
    glBindVertexArray(0);
}

unsigned int createBoxes(unsigned int &VAO, const std::vector<glm::vec4> pts){
    std::vector <float> vertices; 
    vertices.reserve(pts.size()*8);
    for (size_t i = 0; i < pts.size(); i++){
        float x1 = pts[i].x;
        float y1 = pts[i].y;
        float x2 = pts[i].z;
        float y2 = pts[i].w;

         // Bottom line: (x1,y1) -> (x2,y1)
        vertices.push_back(x1); vertices.push_back(y1);
        vertices.push_back(x2); vertices.push_back(y1);
        
        // Right line: (x2,y1) -> (x2,y2)
        vertices.push_back(x2); vertices.push_back(y1);
        vertices.push_back(x2); vertices.push_back(y2);
        
        // Top line: (x2,y2) -> (x1,y2)
        vertices.push_back(x2); vertices.push_back(y2);
        vertices.push_back(x1); vertices.push_back(y2);
        
        // Left line: (x1,y2) -> (x1,y1)
        vertices.push_back(x1); vertices.push_back(y2);
        vertices.push_back(x1); vertices.push_back(y1);
    }

    unsigned int VBO; 
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return static_cast<int>(vertices.size() / 2);
}

void drawLines(unsigned int VAO, int vertexCount){
    glBindVertexArray(VAO);
    glDrawArrays(GL_LINES, 0, vertexCount);
    glBindVertexArray(0);
}

float getRandom(){
    return (rand() % 1000 ) / 1000.0f;
}

int main(){
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(800, 800,"barnes-hut", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    unsigned int shaderProgram = createShaderProgram();
    unsigned int shaderBoxProgram = createBoxShaderProgram();

    srand(static_cast<unsigned>(time(nullptr))); //seed rand 
   
    //instanced circle pos 
    std::vector<glm::vec2> offsets; 
    for (size_t i = 0; i < 5000; i++){
        float theta = getRandom() * PI * 2.0f;
        float radius = getRandom();
        radius *= radius;
        float x = cos(theta) * radius; 
        float y = sin(theta) * radius;        
        offsets.push_back(glm::vec2(x, y));
    }

    

    //quadtree line pos 
    Quadtree tree = Quadtree(offsets);
    Quadtree::quadtree qt = tree.build();
    std::vector<glm::vec4>linePts = qt.nodeLoc;

    //instance VBOing and drawing shapes 
    unsigned int VAO, instanceVBO, boxVAO; 
    int indexCount = createCircle(VAO);

    glGenBuffers(1,&instanceVBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, offsets.size() * sizeof(glm::vec2), offsets.data(), GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), (void*)0);
    glVertexAttribDivisor(1, 1);

    glBindVertexArray(0);

    // Geometry for a unit line (2 vertices, 0,0 -> 1,0)    

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 move = glm::translate(model, glm::vec3(0.0f, 0.0f, z));

    std::vector<float> angles(offsets.size(), 0.0f);
    float radius = 0.001f;

    

    while (!glfwWindowShouldClose(window)) {
        // Clear the screen
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        for (size_t i =0; i < offsets.size(); i++){
            angles[i] += 0.01f;
            offsets[i].x += cos(angles[i]) * radius; 
            offsets[i].y += sin(angles[i]) * radius;
        }

        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, offsets.size() * sizeof(glm::vec2), offsets.data());

        glUseProgram(shaderProgram);

        int modelLoc = glGetUniformLocation(shaderProgram, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(move));
        drawCircle(VAO, indexCount, offsets.size());


      
        Quadtree tree = Quadtree(offsets);
        Quadtree::quadtree qt = tree.build();
        std::vector<glm::vec4>linePts = qt.nodeLoc;
        int vertexCount = createBoxes(boxVAO, linePts);
        

        glUseProgram(shaderBoxProgram);

        int boxModelLoc = glGetUniformLocation(shaderBoxProgram, "model");
        glUniformMatrix4fv(boxModelLoc, 1, GL_FALSE, glm::value_ptr(model));

        drawLines(boxVAO, vertexCount);
        
        glfwSwapBuffers(window);
        glfwPollEvents();

    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}