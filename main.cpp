// Save as main.cpp
#include <GL/glut.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

// --- Global Variables ---
GLuint texFloor, texWall, texCouch, texTable, texBags, texWallArt, texRug;
GLuint texChair , texCup, texTeapot ,texlamp;
GLuint texVase;    // vase texture

// Camera
float camRadius = 12.0f;
float camYaw = 0.0f;
float camPitch = 0.3f;
float camAngle = 0.0f;
float lastX, lastY;
bool mouseDown = false;
bool autoOrbit = false;

// Lamp toggle
bool lampEnabled = true;

// --- Data Structures ---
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

// --- Utility ---
static void normalizeVec(float &x, float &y, float &z) {
    float len = sqrtf(x*x + y*y + z*z);
    if(len > 1e-8f) { x/=len; y/=len; z/=len; }
}

// --- OBJ Loader ---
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
            mesh.minB.x = std::min(mesh.minB.x, v.x);
            mesh.minB.y = std::min(mesh.minB.y, v.y);
            mesh.minB.z = std::min(mesh.minB.z, v.z);
            mesh.maxB.x = std::max(mesh.maxB.x, v.x);
            mesh.maxB.y = std::max(mesh.maxB.y, v.y);
            mesh.maxB.z = std::max(mesh.maxB.z, v.z);
        } else if (line.substr(0, 3) == "vt ") {
            std::istringstream s(line.substr(3));
            UV uv; s >> uv.u >> uv.v;
            mesh.uvs.push_back(uv);
        } else if (line.substr(0, 3) == "vn ") {
            std::istringstream s(line.substr(3));
            Normal n; s >> n.nx >> n.ny >> n.nz;
            mesh.normals.push_back(n);
        } else if (line.substr(0, 2) == "f ") {
            std::istringstream s(line.substr(2));
            std::string segment;
            std::vector<FaceVertex> face;
            while (s >> segment) {
                FaceVertex fv = {0,0,0};
                size_t firstSlash = segment.find('/');
                size_t secondSlash = std::string::npos;
                if(firstSlash != std::string::npos) secondSlash = segment.find('/', firstSlash + 1);
                if(firstSlash == std::string::npos) {
                    fv.vIndex = atoi(segment.c_str());
                } else {
                    std::string vStr = segment.substr(0, firstSlash);
                    fv.vIndex = atoi(vStr.c_str());
                    if(secondSlash != std::string::npos) {
                        if(secondSlash - firstSlash > 1) {
                            std::string vtStr = segment.substr(firstSlash + 1, secondSlash - firstSlash - 1);
                            fv.uvIndex = atoi(vtStr.c_str());
                        }
                        std::string vnStr = segment.substr(secondSlash + 1);
                        fv.nIndex = atoi(vnStr.c_str());
                    } else {
                        std::string vtStr = segment.substr(firstSlash + 1);
                        fv.uvIndex = atoi(vtStr.c_str());
                    }
                }
                face.push_back(fv);
            }
            if(face.size() >= 3) mesh.faces.push_back(face);
        }
    }
    std::cout << "Loaded OBJ: " << filename << " Verts: " << mesh.vertices.size()
              << " UVs: " << mesh.uvs.size() << " Normals: " << mesh.normals.size()
              << " Faces: " << mesh.faces.size() << std::endl;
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
    GLenum format = (channels == 3) ? GL_RGB : GL_RGBA;
    gluBuild2DMipmaps(GL_TEXTURE_2D, (format == GL_RGBA) ? 4 : 3, width, height, format, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    stbi_image_free(data);
    return texID;
}

// --- Compute Normals ---
void computeVertexAveragedNormals(const Mesh& mesh, std::vector<Normal>& outAvg) {
    outAvg.assign(mesh.vertices.size(), {0.0f,0.0f,0.0f});
    std::vector<int> count(mesh.vertices.size(), 0);
    if(!mesh.normals.empty()) {
        for(const auto &face : mesh.faces) {
            for(const auto &fv : face) {
                if(fv.nIndex > 0 && fv.nIndex <= (int)mesh.normals.size()) {
                    int vi = fv.vIndex - 1;
                    int ni = fv.nIndex - 1;
                    outAvg[vi].nx += mesh.normals[ni].nx;
                    outAvg[vi].ny += mesh.normals[ni].ny;
                    outAvg[vi].nz += mesh.normals[ni].nz;
                    count[vi] += 1;
                }
            }
        }
        for(size_t i=0;i<outAvg.size();++i) {
            if(count[i] > 0) { normalizeVec(outAvg[i].nx,outAvg[i].ny,outAvg[i].nz); }
            else outAvg[i] = {0.0f,1.0f,0.0f};
        }
    }
}

// --- Box UV Generator ---
void generateBoxUV(Mesh& mesh, float tileU=1.0f, float tileV=1.0f) {
    if(mesh.vertices.empty()) return;
    size_t nV = mesh.vertices.size();
    mesh.uvs.assign(nV, {0.0f,0.0f});
    Vertex minb = mesh.minB; Vertex maxb = mesh.maxB;
    float dx = maxb.x - minb.x; float dy = maxb.y - minb.y; float dz = maxb.z - minb.z;
    if(dx < 1e-6f) dx = 1.0f; if(dy < 1e-6f) dy = 1.0f; if(dz < 1e-6f) dz = 1.0f;
    std::vector<Normal> avg; computeVertexAveragedNormals(mesh, avg);
    for(size_t i=0;i<nV;++i) {
        Vertex v = mesh.vertices[i]; Normal n = avg[i];
        float anx=fabsf(n.nx), any=fabsf(n.ny), anz=fabsf(n.nz), u=0.0f, vcoord=0.0f;
        if(anx>=any && anx>=anz){ u=(v.z-minb.z)/dz; vcoord=(v.y-minb.y)/dy; }
        else if(any>=anx && any>=anz){ u=(v.x-minb.x)/dx; vcoord=(v.z-minb.z)/dz; }
        else{ u=(v.x-minb.x)/dx; vcoord=(v.y-minb.y)/dy; }
        mesh.uvs[i].u = u*tileU; mesh.uvs[i].v = vcoord*tileV;
    }
    for(auto &face : mesh.faces) for(auto &fv : face) fv.uvIndex=fv.vIndex;
}

// --- Draw Mesh ---
void drawMesh(const Mesh& mesh, GLuint texture) {
    if(texture != 0){ glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texture); }
    else glDisable(GL_TEXTURE_2D);

    GLfloat white[]={1,1,1,1};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, white);

    for(size_t i=0;i<mesh.faces.size();++i){
        glBegin(GL_POLYGON);
        for(size_t j=0;j<mesh.faces[i].size();++j){
            int vi = mesh.faces[i][j].vIndex-1;
            int ti = mesh.faces[i][j].uvIndex-1;
            int ni = mesh.faces[i][j].nIndex-1;

            if(ni>=0 && ni<(int)mesh.normals.size())
                glNormal3f(mesh.normals[ni].nx,mesh.normals[ni].ny,mesh.normals[ni].nz);
            if(ti>=0 && ti<(int)mesh.uvs.size())
                glTexCoord2f(mesh.uvs[ti].u,mesh.uvs[ti].v);
            if(vi>=0 && vi<(int)mesh.vertices.size())
                glVertex3f(mesh.vertices[vi].x,mesh.vertices[vi].y,mesh.vertices[vi].z);
        }
        glEnd();
    }
}

// --- Draw Room ---
void drawRoom(){
    // Floor
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texFloor);
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0); glVertex3f(-12,0,12);
    glTexCoord2f(4,0); glVertex3f(12,0,12);
    glTexCoord2f(4,4); glVertex3f(12,0,-12);
    glTexCoord2f(0,4); glVertex3f(-12,0,-12);
    glEnd();

    // Walls
    glBindTexture(GL_TEXTURE_2D, texWall);
    // Back wall
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glTexCoord2f(0,0); glVertex3f(-12,0,-12);
    glTexCoord2f(4,0); glVertex3f(12,0,-12);
    glTexCoord2f(4,4); glVertex3f(12,8,-12);
    glTexCoord2f(0,4); glVertex3f(-12,8,-12);
    glEnd();
    // Left wall
    glBegin(GL_QUADS);
    glNormal3f(1,0,0);
    glTexCoord2f(0,0); glVertex3f(-12,0,12);
    glTexCoord2f(4,0); glVertex3f(-12,0,-12);
    glTexCoord2f(4,4); glVertex3f(-12,8,-12);
    glTexCoord2f(0,4); glVertex3f(-12,8,12);
    glEnd();
}

// --- Display ---
void display(){
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float angle = autoOrbit ? camAngle + camYaw : camYaw;
    float cx = camRadius*sin(angle)*cos(camPitch);
    float cy = camRadius*sin(camPitch)+4.0f;
    float cz = camRadius*cos(angle)*cos(camPitch);
    gluLookAt(cx,cy,cz,0,1,0,0,1,0);

    // Lights
    GLfloat amb[]={0.6f,0.6f,0.6f,1.0f};
    GLfloat diff[]={0.8f,0.8f,0.7f,1.0f};
    GLfloat pos[]={0.0f,6.0f,0.0f,1.0f};
    glLightfv(GL_LIGHT0,GL_AMBIENT,amb);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,diff);
    glLightfv(GL_LIGHT0,GL_POSITION,pos);

    GLfloat lampPos[]={6.0f,3.0f,6.0f,1.0f};
    GLfloat lampDiff[]={1.0f,0.85f,0.6f,1.0f};
    GLfloat lampSpec[]={1.0f,0.85f,0.6f,1.0f};

    if(lampEnabled){
        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1,GL_POSITION,lampPos);
        glLightfv(GL_LIGHT1,GL_DIFFUSE,lampDiff);
        glLightfv(GL_LIGHT1,GL_SPECULAR,lampSpec);
        glLightf(GL_LIGHT1,GL_CONSTANT_ATTENUATION,0.8f);
        glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,0.05f);
        glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,0.01f);
    }else{
        glDisable(GL_LIGHT1);
    }

    drawRoom();

    // Objects
    glPushMatrix(); glTranslatef(-6.0f,0.0f,-4.0f); glScalef(2.5f,2.5f,2.5f); glRotatef(45,0,1,0);
    drawMesh(meshCouch, texCouch); glPopMatrix();

    glPushMatrix(); glTranslatef(0.0f,0.1f,0.0f); glScalef(3.0f,2.0f,3.0f);
    drawMesh(meshTable, texTable); glPopMatrix();

    glPushMatrix(); glTranslatef(6.0f,0.0f,-2.0f); glScalef(20.0f,20.0f,20.0f);
    drawMesh(meshBags, texBags); glPopMatrix();

    glPushMatrix(); glTranslatef(0.0f,5.0f,-11.9f); glScalef(3.0f,3.0f,3.0f);
    drawMesh(meshWallArt, texWallArt); glPopMatrix();

    glPushMatrix(); glTranslatef(6.0f,0.0f,-6.0f); glScalef(0.9f,0.9f,0.9f);
    drawMesh(meshLamp, texlamp); glPopMatrix();

    // Chair
    glPushMatrix();
    glTranslatef(-6.0f, 2.7f, 6.0f); glRotatef(-80.0f, 0.0f, 1.0f, 0.0f); glScalef(4.0f, 4.0f, 4.0f);
    drawMesh(meshChair, texChair);
    glPopMatrix();

    // Cup
    glPushMatrix();
    glTranslatef(0.6f, 2.4f, -0.2f); glScalef(8.0f, 8.0f, 8.0f);
    drawMesh(meshCup, texCup);
    glPopMatrix();

    // Teapot
    glPushMatrix();
    glTranslatef(-0.6f, 3.0f, 0.3f); glRotatef(30,0,1,0); glScalef(2.7f,2.7f,2.7f);
    drawMesh(meshTeapot, texTeapot);
    glPopMatrix();

    // Vase
    glPushMatrix();
    glTranslatef(3.0f, 0.1f, -7.0f); glScalef(0.03f,0.03f,0.03f);
    drawMesh(meshVase, texVase);
    glPopMatrix();

    // Rug
    glPushMatrix();
    glTranslatef(0.0f, 0.01f, 0.0f); glScalef(4.0f, 0.1f, 4.0f);
    drawMesh(meshRug, texRug);
    glPopMatrix();

    glutSwapBuffers();
}

// --- Reshape ---
void reshape(int w,int h){ 
    glViewport(0,0,w,h); 
    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity(); 
    gluPerspective(60,(float)w/h,0.1,100); 
    glMatrixMode(GL_MODELVIEW); 
}

// --- Mouse/Keyboard ---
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
    if(key == 'l' || key == 'L'){
        lampEnabled = !lampEnabled;
        if(lampEnabled) glEnable(GL_LIGHT1);
        else glDisable(GL_LIGHT1);
    }
    glutPostRedisplay();
}
void idle(){ if(autoOrbit){ camAngle += 0.002f; glutPostRedisplay(); }}

// --- Init ---
void init(){
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);

    // --- Load textures ---
texFloor = loadTexture("textur/flor.png");
texWall = loadTexture("textur/sofa.png");
texCouch = loadTexture("textur/pillow.png");
texTable = loadTexture("textur/flor.png");
texBags = loadTexture("textur/image.png");
texWallArt = loadTexture("textur/couch.png");
texRug = loadTexture("textur/tappi.png");
texChair = loadTexture("textur/korsi.png"); // Chair texture
texCup = loadTexture("textur/creme.png");
texTeapot = loadTexture("textur/creme.png");
texVase = loadTexture("textur/i.png"); // Vase texture
texlamp = loadTexture("textur/PIL.png");

// --- Load objects and generate UVs ---
loadOBJ("object/vase.obj", meshVase); generateBoxUV(meshVase);

loadOBJ("object/sofa.obj", meshCouch); generateBoxUV(meshCouch);
loadOBJ("object/table.obj", meshTable); generateBoxUV(meshTable);
loadOBJ("object/bags.obj", meshBags); generateBoxUV(meshBags);
loadOBJ("object/teapot.obj", meshTeapot); generateBoxUV(meshTeapot);
loadOBJ("object/cup.obj", meshCup); generateBoxUV(meshCup);

// --- Wall Art: Planar UV mapping ---
loadOBJ("object/wallart.obj", meshWallArt);
meshWallArt.uvs.resize(meshWallArt.vertices.size());
Vertex minb = meshWallArt.minB;
Vertex maxb = meshWallArt.maxB;
float dx = maxb.x - minb.x; if(dx < 1e-6f) dx = 1.0f;
float dy = maxb.y - minb.y; if(dy < 1e-6f) dy = 1.0f;
for(size_t i=0; i<meshWallArt.vertices.size(); ++i){
    meshWallArt.uvs[i].u = (meshWallArt.vertices[i].x - minb.x) / dx;
    meshWallArt.uvs[i].v = (meshWallArt.vertices[i].y - minb.y) / dy;
}
// Assign uvIndex = vIndex for all faces
for(auto &face : meshWallArt.faces)
    for(auto &fv : face) fv.uvIndex = fv.vIndex;

loadOBJ("object/lamp.obj", meshLamp); generateBoxUV(meshLamp);
loadOBJ("object/tapi.obj", meshRug); generateBoxUV(meshRug);
loadOBJ("object/chair.obj", meshChair); generateBoxUV(meshChair); // Chair UVs

}

// --- Main ---
int main(int argc,char** argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1280,720);
    glutCreateWindow("3D Living Room Scene");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutSpecialFunc(keyboard);
    glutKeyboardFunc(normalKeys); // <-- toggle lamp with L
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}
