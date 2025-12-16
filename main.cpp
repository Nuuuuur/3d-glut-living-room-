// Save as main.cpp
#include <GL/glew.h>
#include <GL/glut.h>
#include <GL/gl.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <ctime>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// --- Variables Globales ---
GLuint programID;
GLuint VAO_couch, VBO_couch, NBO_couch;
GLuint VAO_table, VBO_table, NBO_table;
GLuint VAO_chair, VBO_chair, NBO_chair;
GLuint VAO_lamp, VBO_lamp, NBO_lamp;

// Textures
GLuint texFloor, texWall, texCouch, texTable, texBags, texWallArt, texRug;
GLuint texChair, texCup, texTeapot, texlamp;
GLuint texVase;

// Shaders
const char* vertexShaderSource = R"(
#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    int type; // 0=directionnelle, 1=ponctuelle, 2=spot
    vec3 direction;
    float cutoff;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform Material material;
uniform Light light;
uniform vec3 viewPos;
uniform int illuminationMode; // 0=Lambert, 1=Spéculaire, 2=Glossy
uniform sampler2D texture1;

void main()
{
    // Vecteurs
    vec3 norm = normalize(Normal);
    vec3 lightDir;
    
    // Déterminer la direction de la lumière selon le type
    if(light.type == 0) {
        // Lumière directionnelle
        lightDir = normalize(-light.direction);
    } else {
        // Lumière ponctuelle ou spot
        lightDir = normalize(light.position - FragPos);
    }
    
    // Éclairage ambiant
    vec3 ambient = light.ambient * material.ambient;
    
    // Éclairage diffus (Lambert)
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * (diff * material.diffuse);
    
    // Éclairage spéculaire
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = 0.0;
    
    if(illuminationMode == 1 || illuminationMode == 2) {
        // Mode spéculaire ou glossy
        spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
        if(illuminationMode == 2) {
            // Mode glossy - shininess réduit
            spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess * 0.3);
        }
    }
    vec3 specular = light.specular * (spec * material.specular);
    
    // Atténuation pour lumières ponctuelles
    float attenuation = 1.0;
    if(light.type == 1 || light.type == 2) {
        float distance = length(light.position - FragPos);
        attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * (distance * distance));
    }
    
    // Spot light
    if(light.type == 2) {
        float theta = dot(lightDir, normalize(-light.direction));
        if(theta < light.cutoff) {
            attenuation = 0.0;
        }
    }
    
    // Résultat final
    vec3 result = (ambient + diffuse + specular) * attenuation;
    
    // Application de la texture
    vec4 texColor = texture(texture1, TexCoord);
    FragColor = vec4(result, 1.0) * texColor;
}
)";

// Variables d'illumination
int illuminationMode = 0; // 0=Lambert, 1=Spéculaire, 2=Glossy
int lightType = 0; // 0=Directionnelle, 1=Ponctuelle, 2=Spot

// Caméra
float camRadius = 12.0f;
float camYaw = 0.0f;
float camPitch = 0.3f;
float camAngle = 0.0f;
float lastX, lastY;
bool mouseDown = false;
bool autoOrbit = false;

// Contrôles lumière
bool lampEnabled = true;
bool mainLightEnabled = true;
float lightIntensity = 1.0f;

// Animation chaise
bool chairAnimation = false;
float chairAngle = 0.0f;

// --- Structures de données ---
struct Vertex { float x, y, z; };
struct UV { float u, v; };
struct Normal { float nx, ny, nz; };
struct FaceVertex { int vIndex, uvIndex, nIndex; };

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<UV> uvs;
    std::vector<Normal> normals;
    std::vector<std::vector<FaceVertex>> faces;
    Vertex minB{1e9f,1e9f,1e9f}, maxB{-1e9f,-1e9f,-1e9f};
};

// Meshes
Mesh meshCouch, meshTable, meshBags, meshWallArt, meshLamp, meshRug, meshChair;
Mesh meshCup, meshTeapot, meshVase;

// --- Fonctions Shaders ---
GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    
    // Vérification compilation
    GLint success;
    GLchar infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if(!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cout << "ERREUR compilation shader: " << infoLog << std::endl;
    }
    return shader;
}

void createShaderProgram() {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    
    programID = glCreateProgram();
    glAttachShader(programID, vertexShader);
    glAttachShader(programID, fragmentShader);
    glLinkProgram(programID);
    
    // Vérification linkage
    GLint success;
    GLchar infoLog[512];
    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if(!success) {
        glGetProgramInfoLog(programID, 512, NULL, infoLog);
        std::cout << "ERREUR linkage shader: " << infoLog << std::endl;
    }
    
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

// --- Fonctions utilitaires ---
static void normalizeVec(float &x, float &y, float &z) {
    float len = sqrtf(x*x + y*y + z*z);
    if(len > 1e-8f) { x/=len; y/=len; z/=len; }
}

// --- Chargement OBJ ---
void loadOBJ(const std::string& filename, Mesh& mesh) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Failed to open OBJ file: " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(file, line)) {
        if(line.empty()) continue;
        if (line.substr(0, 2) == "v ") {
            std::istringstream s(line.substr(2));
            Vertex v; s >> v.x >> v.y >> v.z;
            mesh.vertices.push_back(v);
        } else if (line.substr(0, 3) == "vn ") {
            std::istringstream s(line.substr(3));
            Normal n; s >> n.nx >> n.ny >> n.nz;
            mesh.normals.push_back(n);
        } else if (line.substr(0, 3) == "vt ") {
            std::istringstream s(line.substr(3));
            UV uv; s >> uv.u >> uv.v;
            mesh.uvs.push_back(uv);
        } else if (line.substr(0, 2) == "f ") {
            std::istringstream s(line.substr(2));
            std::string segment;
            std::vector<FaceVertex> face;
            while (s >> segment) {
                FaceVertex fv = {0,0,0};
                size_t firstSlash = segment.find('/');
                size_t secondSlash = segment.find('/', firstSlash + 1);
                
                fv.vIndex = atoi(segment.substr(0, firstSlash).c_str());
                if(secondSlash != string::npos) {
                    fv.uvIndex = atoi(segment.substr(firstSlash + 1, secondSlash - firstSlash - 1).c_str());
                    fv.nIndex = atoi(segment.substr(secondSlash + 1).c_str());
                }
                face.push_back(fv);
            }
            if(face.size() >= 3) mesh.faces.push_back(face);
        }
    }
    std::cout << "Loaded OBJ: " << filename << std::endl;
}

// --- Texture Loader ---
GLuint loadTexture(const char* fileName) {
    int width, height, channels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(fileName, &width, &height, &channels, 0);
    if (!data) {
        std::cerr << "Failed to load texture: " << fileName << std::endl;
        return 0;
    }
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return texID;
}

// --- Création VAO/VBO pour un mesh ---
void setupMeshVAO(Mesh& mesh, GLuint& VAO, GLuint& VBO, GLuint& NBO) {
    // Conversion des données pour OpenGL
    vector<float> verticesArray;
    vector<float> normalsArray;
    
    for(const auto& face : mesh.faces) {
        for(const auto& fv : face) {
            if(fv.vIndex > 0 && fv.vIndex <= mesh.vertices.size()) {
                Vertex v = mesh.vertices[fv.vIndex-1];
                verticesArray.push_back(v.x);
                verticesArray.push_back(v.y);
                verticesArray.push_back(v.z);
            }
            
            if(fv.nIndex > 0 && fv.nIndex <= mesh.normals.size()) {
                Normal n = mesh.normals[fv.nIndex-1];
                normalsArray.push_back(n.nx);
                normalsArray.push_back(n.ny);
                normalsArray.push_back(n.nz);
            }
        }
    }
    
    // Création VAO/VBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &NBO);
    
    glBindVertexArray(VAO);
    
    // Vertices
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, verticesArray.size() * sizeof(float), verticesArray.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Normales
    glBindBuffer(GL_ARRAY_BUFFER, NBO);
    glBufferData(GL_ARRAY_BUFFER, normalsArray.size() * sizeof(float), normalsArray.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

// --- Dessiner un mesh avec shaders ---
void drawMeshWithShaders(GLuint VAO, GLuint texture, glm::mat4 model, int vertexCount) {
    glUseProgram(programID);
    
    // Matrices
    glm::mat4 view;
    float angle = autoOrbit ? camAngle + camYaw : camYaw;
    float cx = camRadius*sin(angle)*cos(camPitch);
    float cy = camRadius*sin(camPitch)+4.0f;
    float cz = camRadius*cos(angle)*cos(camPitch);
    view = glm::lookAt(glm::vec3(cx, cy, cz), glm::vec3(0, 1, 0), glm::vec3(0, 1, 0));
    
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), 1280.0f/720.0f, 0.1f, 100.0f);
    
    GLint modelLoc = glGetUniformLocation(programID, "model");
    GLint viewLoc = glGetUniformLocation(programID, "view");
    GLint projLoc = glGetUniformLocation(programID, "projection");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    
    // Lumière
    GLint lightPosLoc = glGetUniformLocation(programID, "light.position");
    GLint lightAmbLoc = glGetUniformLocation(programID, "light.ambient");
    GLint lightDiffLoc = glGetUniformLocation(programID, "light.diffuse");
    GLint lightSpecLoc = glGetUniformLocation(programID, "light.specular");
    GLint lightTypeLoc = glGetUniformLocation(programID, "light.type");
    GLint lightDirLoc = glGetUniformLocation(programID, "light.direction");
    GLint lightCutoffLoc = glGetUniformLocation(programID, "light.cutoff");
    
    glm::vec3 lightPos = glm::vec3(0.0f, 10.0f, 0.0f);
    glm::vec3 lightAmb = glm::vec3(0.2f * lightIntensity);
    glm::vec3 lightDiff = glm::vec3(0.8f * lightIntensity);
    glm::vec3 lightSpec = glm::vec3(1.0f * lightIntensity);
    
    glUniform3f(lightPosLoc, lightPos.x, lightPos.y, lightPos.z);
    glUniform3f(lightAmbLoc, lightAmb.x, lightAmb.y, lightAmb.z);
    glUniform3f(lightDiffLoc, lightDiff.x, lightDiff.y, lightDiff.z);
    glUniform3f(lightSpecLoc, lightSpec.x, lightSpec.y, lightSpec.z);
    glUniform1i(lightTypeLoc, lightType);
    glUniform3f(lightDirLoc, 0.0f, -1.0f, 0.0f);
    glUniform1f(lightCutoffLoc, glm::cos(glm::radians(30.0f)));
    
    // Matériau
    GLint matAmbLoc = glGetUniformLocation(programID, "material.ambient");
    GLint matDiffLoc = glGetUniformLocation(programID, "material.diffuse");
    GLint matSpecLoc = glGetUniformLocation(programID, "material.specular");
    GLint matShineLoc = glGetUniformLocation(programID, "material.shininess");
    
    glm::vec3 matAmb, matDiff, matSpec;
    float shine = 32.0f;
    
    switch(illuminationMode) {
        case 0: // Lambert
            matAmb = glm::vec3(0.2f);
            matDiff = glm::vec3(0.8f);
            matSpec = glm::vec3(0.0f);
            shine = 2.0f;
            break;
        case 1: // Spéculaire
            matAmb = glm::vec3(0.1f);
            matDiff = glm::vec3(0.6f);
            matSpec = glm::vec3(1.0f);
            shine = 64.0f;
            break;
        case 2: // Glossy
            matAmb = glm::vec3(0.1f);
            matDiff = glm::vec3(0.5f);
            matSpec = glm::vec3(0.8f);
            shine = 16.0f;
            break;
    }
    
    glUniform3f(matAmbLoc, matAmb.x, matAmb.y, matAmb.z);
    glUniform3f(matDiffLoc, matDiff.x, matDiff.y, matDiff.z);
    glUniform3f(matSpecLoc, matSpec.x, matSpec.y, matSpec.z);
    glUniform1f(matShineLoc, shine);
    
    // Autres uniforms
    GLint viewPosLoc = glGetUniformLocation(programID, "viewPos");
    glUniform3f(viewPosLoc, cx, cy, cz);
    
    GLint illumModeLoc = glGetUniformLocation(programID, "illuminationMode");
    glUniform1i(illumModeLoc, illuminationMode);
    
    // Texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    GLint texLoc = glGetUniformLocation(programID, "texture1");
    glUniform1i(texLoc, 0);
    
    // Dessin
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

// --- Dessin de la scène ---
void display(){
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    if(autoOrbit) camAngle += 0.002f;
    if(chairAnimation) chairAngle += 0.5f;
    
    // Activer le programme shader
    glUseProgram(programID);
    
    // Dessiner les objets avec shaders
    
    // Canapé
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-6.0f, 0.0f, -4.0f));
    model = glm::scale(model, glm::vec3(2.5f, 2.5f, 2.5f));
    model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0, 1, 0));
    drawMeshWithShaders(VAO_couch, texCouch, model, meshCouch.faces.size() * 3);
    
    // Table
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.1f, 0.0f));
    model = glm::scale(model, glm::vec3(3.0f, 2.0f, 3.0f));
    drawMeshWithShaders(VAO_table, texTable, model, meshTable.faces.size() * 3);
    
    // Chaise avec animation
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-6.0f, 2.7f, 6.0f));
    model = glm::rotate(model, glm::radians(-80.0f + chairAngle), glm::vec3(0, 1, 0));
    model = glm::scale(model, glm::vec3(4.0f, 4.0f, 4.0f));
    drawMeshWithShaders(VAO_chair, texChair, model, meshChair.faces.size() * 3);
    
    // Lampe
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(6.0f, 0.0f, -6.0f));
    model = glm::scale(model, glm::vec3(0.9f, 0.9f, 0.9f));
    drawMeshWithShaders(VAO_lamp, texlamp, model, meshLamp.faces.size() * 3);
    
    // Désactiver le shader pour le reste
    glUseProgram(0);
    
    // Dessiner le sol et murs avec OpenGL classique
    glEnable(GL_TEXTURE_2D);
    
    // Sol
    glBindTexture(GL_TEXTURE_2D, texFloor);
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0); glVertex3f(-12,0,12);
    glTexCoord2f(4,0); glVertex3f(12,0,12);
    glTexCoord2f(4,4); glVertex3f(12,0,-12);
    glTexCoord2f(0,4); glVertex3f(-12,0,-12);
    glEnd();
    
    // Mur arrière
    glBindTexture(GL_TEXTURE_2D, texWall);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glTexCoord2f(0,0); glVertex3f(-12,0,-12);
    glTexCoord2f(4,0); glVertex3f(12,0,-12);
    glTexCoord2f(4,4); glVertex3f(12,8,-12);
    glTexCoord2f(0,4); glVertex3f(-12,8,-12);
    glEnd();
    
    glDisable(GL_TEXTURE_2D);
    
    // Afficher les informations
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1280, 0, 720);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glColor3f(1, 1, 1);
    glRasterPos2f(10, 700);
    std::string modeText;
    switch(illuminationMode) {
        case 0: modeText = "Mode: Lambert"; break;
        case 1: modeText = "Mode: Speculaire"; break;
        case 2: modeText = "Mode: Glossy"; break;
    }
    for(char c : modeText) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
    
    glRasterPos2f(10, 680);
    std::string lightText;
    switch(lightType) {
        case 0: lightText = "Lumiere: Directionnelle"; break;
        case 1: lightText = "Lumiere: Ponctuelle"; break;
        case 2: lightText = "Lumiere: Spot"; break;
    }
    for(char c : lightText) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glutSwapBuffers();
}

// --- Callbacks ---
void reshape(int w,int h){ 
    glViewport(0,0,w,h);
}

void mouse(int button, int state, int x, int y){ 
    if(button == GLUT_LEFT_BUTTON) mouseDown = (state == GLUT_DOWN);
    lastX = x; lastY = y;
}

void motion(int x, int y){
    if(mouseDown){
        camYaw += (x - lastX) * 0.01f;
        camPitch += (y - lastY) * 0.01f;
        lastX = x; lastY = y;
        glutPostRedisplay();
    }
}

void keyboard(int key,int x,int y){
    switch(key){
        case GLUT_KEY_UP: camPitch += 0.05f; break;
        case GLUT_KEY_DOWN: camPitch -= 0.05f; break;
        case GLUT_KEY_LEFT: camYaw -= 0.05f; break;
        case GLUT_KEY_RIGHT: camYaw += 0.05f; break;
        case GLUT_KEY_PAGE_UP: camRadius -= 0.5f; if(camRadius < 2.0f) camRadius = 2.0f; break;
        case GLUT_KEY_PAGE_DOWN: camRadius += 0.5f; break;
    }
    glutPostRedisplay();
}

void normalKeys(unsigned char key, int x, int y){
    switch(key) {
        case '1': // Mode Lambert
            illuminationMode = 0;
            std::cout << "Mode Lambert active" << std::endl;
            break;
        case '2': // Mode Speculaire
            illuminationMode = 1;
            std::cout << "Mode Speculaire active" << std::endl;
            break;
        case '3': // Mode Glossy
            illuminationMode = 2;
            std::cout << "Mode Glossy active" << std::endl;
            break;
        case '4': // Lumière directionnelle
            lightType = 0;
            std::cout << "Lumiere directionnelle" << std::endl;
            break;
        case '5': // Lumière ponctuelle
            lightType = 1;
            std::cout << "Lumiere ponctuelle" << std::endl;
            break;
        case '6': // Spot
            lightType = 2;
            std::cout << "Spot active" << std::endl;
            break;
        case 'l': case 'L': // Toggle lampe
            lampEnabled = !lampEnabled;
            std::cout << "Lampe: " << (lampEnabled ? "ON" : "OFF") << std::endl;
            break;
        case '+': // Augmenter intensité
            lightIntensity += 0.1f;
            if(lightIntensity > 2.0f) lightIntensity = 2.0f;
            std::cout << "Intensite: " << lightIntensity << std::endl;
            break;
        case '-': // Diminuer intensité
            lightIntensity -= 0.1f;
            if(lightIntensity < 0.1f) lightIntensity = 0.1f;
            std::cout << "Intensite: " << lightIntensity << std::endl;
            break;
        case 'a': case 'A': // Animation chaise
            chairAnimation = !chairAnimation;
            std::cout << "Animation chaise: " << (chairAnimation ? "ON" : "OFF") << std::endl;
            break;
        case 'o': case 'O': // Auto orbit
            autoOrbit = !autoOrbit;
            std::cout << "Auto orbit: " << (autoOrbit ? "ON" : "OFF") << std::endl;
            break;
        case 27: // ESC
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void idle(){ 
    glutPostRedisplay();
}

// --- Initialisation ---
void init(){
    // Initialiser GLEW
    glewExperimental = GL_TRUE;
    if(glewInit() != GLEW_OK) {
        std::cerr << "Erreur GLEW" << std::endl;
        exit(1);
    }
    
    // Configuration OpenGL
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    
    // Créer les shaders
    createShaderProgram();
    
    // Charger les textures
    texFloor = loadTexture("textur/flor.png");
    texWall = loadTexture("textur/sofa.png");
    texCouch = loadTexture("textur/pillow.png");
    texTable = loadTexture("textur/flor.png");
    texChair = loadTexture("textur/korsi.png");
    texlamp = loadTexture("textur/PIL.png");
    
    // Charger les objets
    loadOBJ("object/sofa.obj", meshCouch);
    loadOBJ("object/table.obj", meshTable);
    loadOBJ("object/chair.obj", meshChair);
    loadOBJ("object/lamp.obj", meshLamp);
    
    // Créer les VAOs
    setupMeshVAO(meshCouch, VAO_couch, VBO_couch, NBO_couch);
    setupMeshVAO(meshTable, VAO_table, VBO_table, NBO_table);
    setupMeshVAO(meshChair, VAO_chair, VBO_chair, NBO_chair);
    setupMeshVAO(meshLamp, VAO_lamp, VBO_lamp, NBO_lamp);
    
    std::cout << "\n=== CONTROLES ===" << std::endl;
    std::cout << "1, 2, 3: Changer mode illumination (Lambert/Speculaire/Glossy)" << std::endl;
    std::cout << "4, 5, 6: Changer type lumiere (Directionnelle/Ponctuelle/Spot)" << std::endl;
    std::cout << "L: Toggle lampe" << std::endl;
    std::cout << "+/-: Augmenter/diminuer intensite lumiere" << std::endl;
    std::cout << "A: Toggle animation chaise" << std::endl;
    std::cout << "O: Toggle auto-orbit" << std::endl;
    std::cout << "Fleches: Deplacer camera" << std::endl;
    std::cout << "Page Up/Down: Zoom" << std::endl;
    std::cout << "ESC: Quitter" << std::endl;
    std::cout << "=================\n" << std::endl;
}

// --- Main ---
int main(int argc,char** argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1280,720);
    glutCreateWindow("TP6 - Modeles d'Illumination avec Shaders GLSL");
    
    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutSpecialFunc(keyboard);
    glutKeyboardFunc(normalKeys);
    glutIdleFunc(idle);
    
    glutMainLoop();
    return 0;
}