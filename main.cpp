#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <queue>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
constexpr int N=19;
constexpr float S=3.2f, H=3.25f;
using V=glm::vec3;
using Cell=std::array<int,2>;
struct Vertex { V p, n; float material; };
struct Lamp { V p; float power; };
bool openCell[N][N]{};
std::vector<Cell> cells;
std::vector<Vertex> mesh;
std::vector<Lamp> lamps;
struct DoorView { V position, facing; };
std::vector<DoorView> doorViews;
std::mt19937 rng;
float rand01() { return std::uniform_real_distribution<float>(0,1)(rng); }
bool isOpen(int x,int z) { return x>=0 && z>=0 && x<N && z<N && openCell[z][x]; }
float ground(float z) { return std::clamp(z-4*S,0.0f,7*S)*0.13f; }
V point(float x,float z,float h=0) { return {x,ground(z)+h,z}; }
void quad(V a,V b,V c,V d,V normal,float mat) {
    for(V p : {a,b,c,a,c,d}) mesh.push_back({p,normal,mat});
}
void box(V lo,V hi,float m) {
    float x=lo.x,y=lo.y,z=lo.z,X=hi.x,Y=hi.y,Z=hi.z;
    quad({x,y,z},{X,y,z},{X,Y,z},{x,Y,z},{0,0,-1},m);
    quad({X,y,Z},{x,y,Z},{x,Y,Z},{X,Y,Z},{0,0,1},m);
    quad({x,y,Z},{x,y,z},{x,Y,z},{x,Y,Z},{-1,0,0},m);
    quad({X,y,z},{X,y,Z},{X,Y,Z},{X,Y,z},{1,0,0},m);
    quad({x,Y,z},{X,Y,z},{X,Y,Z},{x,Y,Z},{0,1,0},m);
    quad({x,y,Z},{X,y,Z},{X,y,z},{x,y,z},{0,-1,0},m);
}
void generateLayout() {
    // Depth-first spanning tree on a 9 by 9 lattice, then add loops.
    std::vector<Cell> stack{{1,1}};
    openCell[1][1]=true;
    constexpr int dx[]={2,-2,0,0}, dz[]={0,0,2,-2};
    while(!stack.empty()) {
        auto [x,z]=stack.back();
        std::vector<int> choices;
        for(int i=0;i<4;i++) {
            int a=x+dx[i],b=z+dz[i];
            if(a>0 && b>0 && a<N-1 && b<N-1 && !openCell[b][a]) choices.push_back(i);
        }
        if(choices.empty()) { stack.pop_back(); continue; }
        int d=choices[std::uniform_int_distribution<int>(0,int(choices.size())-1)(rng)];
        openCell[z+dz[d]/2][x+dx[d]/2]=true;
        openCell[z+dz[d]][x+dx[d]]=true;
        stack.push_back({x+dx[d],z+dz[d]});
    }
    for(int z=1;z<N-1;z++) for(int x=1;x<N-1;x++) {
        if(isOpen(x,z)) continue;
        bool horizontal=isOpen(x-1,z)&&isOpen(x+1,z);
        bool vertical=isOpen(x,z-1)&&isOpen(x,z+1);
        if((horizontal||vertical)&&rand01()<0.23f) openCell[z][x]=true;
    }
    // Two wider junctions break up the narrow passages.
    for(auto center : {Cell{5,7},Cell{13,13}})
        for(int dz=-1;dz<=1;dz++) for(int dx=-1;dx<=1;dx++)
            openCell[center[1]+dz][center[0]+dx]=true;
    for(int z=0;z<N;z++) for(int x=0;x<N;x++) if(isOpen(x,z)) cells.push_back({x,z});
}
// Add a wall and its trim. a and b are the floor endpoints.
void wall(V a,V b,V n,bool decorate) {
    V up(0,1,0);
    quad(a,b,b+up*H,a+up*H,n,1);
    auto patch=[&](float u,float v,float low,float high,float mat,float offset) {
        V l=glm::mix(a,b,u)+n*offset, r=glm::mix(a,b,v)+n*offset;
        quad(l+up*low,r+up*low,r+up*high,l+up*high,n,mat);
    };
    patch(0,1,0.02f,0.17f,3,0.012f);
    patch(0,1,2.66f,2.73f,4,0.012f);
    if(decorate) {
        // Sealed service doors interrupt the wallpaper.
        V center=(a+b)*.5f+n*1.9f;
        center.y=ground(center.z)+1.65f;
        doorViews.push_back({center,-n});
        patch(.19f,.81f,.03f,2.48f,3,.022f);
        patch(.22f,.78f,.05f,2.40f,6,.026f);
        patch(.25f,.75f,1.99f,2.04f,4,.030f);
        patch(.63f,.70f,1.02f,1.12f,4,.035f);
        patch(.39f,.61f,1.57f,1.76f,3,.033f);
        patch(.43f,.57f,1.63f,1.69f,7,.038f);
    } else if(rand01()<.36f) {
        // Stencilled sector plates, made from wall-aligned triangles.
        static const std::array<std::array<unsigned,7>,12> glyphs={{
            {{14,17,19,21,25,17,14}},{{4,12,4,4,4,4,14}},
            {{14,17,1,2,4,8,31}},{{30,1,1,14,1,1,30}},
            {{2,6,10,18,31,2,2}},{{31,16,16,30,1,1,30}},
            {{14,16,16,30,17,17,14}},{{31,1,2,4,8,8,8}},
            {{14,17,17,14,17,17,14}},{{14,17,17,15,1,1,14}},
            {{14,17,17,31,17,17,17}},{{30,17,17,30,17,17,30}}
        }};
        int sector=(a.x+b.x)*.5f>35 ? 11 : 10;
        int number=std::uniform_int_distribution<int>(0,9)(rng);
        patch(.26f,.74f,1.38f,1.91f,3,.020f);
        auto letter=[&](int index,float start) {
            for(int row=0;row<7;row++) for(int col=0;col<5;col++)
                if(glyphs[index][row] & (1u<<(4-col))) {
                    float u=start+col*.018f;
                    float y=1.81f-row*.048f;
                    patch(u,u+.017f,y-.044f,y,4,.026f);
                }
        };
        letter(sector,.30f);
        letter(number,.47f);
    }
}
void buildMesh() {
    for(auto [x,z]:cells) {
        float l=x*S,r=(x+1)*S,t=z*S,b=(z+1)*S;
        V a=point(l,t),c=point(r,b);
        V normal=glm::normalize(glm::cross(V(0,ground(b)-ground(t),b-t),V(r-l,0,0)));
        quad(a,point(l,b),c,point(r,t),normal,0);
        quad(a+V(0,H,0),point(r,t,H),c+V(0,H,0),point(l,b,H),{0,-1,0},2);
        if(!isOpen(x-1,z)) wall(point(l,b),point(l,t),{1,0,0},rand01()<.19f);
        if(!isOpen(x+1,z)) wall(point(r,t),point(r,b),{-1,0,0},rand01()<.19f);
        if(!isOpen(x,z-1)) wall(point(l,t),point(r,t),{0,0,1},rand01()<.19f);
        if(!isOpen(x,z+1)) wall(point(r,b),point(l,b),{0,0,-1},rand01()<.19f);
        // One fixture per cell, with persistent variations in output.
        float cx=(l+r)/2, cz=(t+b)/2, y=ground(cz)+H;
        box({cx-.43f,y-.13f,cz-.82f},{cx+.43f,y-.035f,cz+.82f},3);
        float strength=rand01();
        if(strength>.12f) {
            box({cx-.34f,y-.145f,cz-.72f},{cx+.34f,y-.13f,cz+.72f},5);
            lamps.push_back({{cx,y-.25f,cz},strength<.35f ? 2.1f : 5.8f});
        }
    }
}
bool fits(float x,float z) {
    constexpr float radius=.22f;
    for(int i=0;i<12;i++) {
        float a=float(i)*6.2831853f/12;
        if(!isOpen(int(std::floor((x+radius*std::cos(a))/S)),
                   int(std::floor((z+radius*std::sin(a))/S)))) return false;
    }
    return x>=0 && z>=0;
}
struct UI { float x,y,r,g,b; };
std::vector<UI> ui;
int fw=1200,fh=800;
void rect(float x,float y,float w,float h,V c) {
    auto v=[&](float a,float b) { return UI{2*a/fw-1,1-2*b/fh,c.r,c.g,c.b}; };
    for(auto p : {v(x,y),v(x+w,y),v(x+w,y+h),v(x,y),v(x+w,y+h),v(x,y+h)}) ui.push_back(p);
}
void mapUI(const Camera& cam) {
    ui.clear();
    float size=std::min(220.0f,fh*.29f), x=fw-size-18, y=18, step=(size-12)/N;
    rect(x-2,y-2,size+4,size+4,{.59f,.49f,.25f});
    rect(x,y,size,size,{.075f,.067f,.043f});
    for(auto [cx,cz]:cells)
        rect(x+6+cx*step,y+6+cz*step,step-.6f,step-.6f,{.42f,.36f,.20f});
    float px=x+6+cam.Position.x/S*step, py=y+6+cam.Position.z/S*step;
    rect(px-2.5f,py-2.5f,5,5,{.83f,.94f,.57f});
    rect(px+cam.Front.x*5-1,py+cam.Front.z*5-1,2,2,{.83f,.94f,.57f});
    rect(fw/2.0f-5,fh/2.0f,10,1,{.77f,.72f,.52f});
    rect(fw/2.0f,fh/2.0f-5,1,10,{.77f,.72f,.52f});
}
void framebuffer(GLFWwindow*,int w,int h) { fw=std::max(w,1); fh=std::max(h,1); glViewport(0,0,fw,fh); }
Camera* activeCamera=nullptr;
bool firstMouse=true;
double lastX=0,lastY=0;
void mouse(GLFWwindow*,double x,double y) {
    if(firstMouse) { lastX=x; lastY=y; firstMouse=false; }
    activeCamera->ProcessMouseMovement(float(x-lastX),float(lastY-y));
    lastX=x; lastY=y;
}
void saveBMP(const fs::path& path) {
    std::vector<unsigned char> rgb(size_t(fw)*fh*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,fw,fh,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    int stride=(fw*3+3)&~3, bytes=stride*fh;
    std::ofstream f(path,std::ios::binary);
    auto u16=[&](uint16_t v){ f.put(char(v)); f.put(char(v>>8)); };
    auto u32=[&](uint32_t v){ for(int i=0;i<4;i++) f.put(char(v>>(8*i))); };
    f.put('B'); f.put('M'); u32(54+bytes); u32(0); u32(54);
    u32(40); u32(fw); u32(fh); u16(1); u16(24); u32(0); u32(bytes);
    u32(0); u32(0); u32(0); u32(0);
    for(int y=0;y<fh;y++) {
        for(int x=0;x<fw;x++) {
            size_t i=(size_t(y)*fw+x)*3;
            f.put(rgb[i+2]); f.put(rgb[i+1]); f.put(rgb[i]);
        }
        for(int j=fw*3;j<stride;j++) f.put(0);
    }
    if(!f) throw std::runtime_error("Screenshot write failed");
}
void placeCamera(Camera& cam,Cell cell,int direction,float pitch=0) {
    cam.Position=point((cell[0]+.5f)*S,(cell[1]+.5f)*S,1.65f);
    constexpr float yaw[]={0,180,90,-90};
    cam.Yaw=yaw[direction]; cam.Pitch=pitch;
    // Recompute the supplied camera's private vectors through its public method.
    cam.ProcessMouseMovement(0,0);
}
}

int main(int argc,char** argv) {
    if(argc>1 && std::string(argv[1])=="--verify") {
        for(unsigned seed=0;seed<200;seed++) {
            for(auto& row:openCell) for(bool& v:row) v=false;
            cells.clear(); rng.seed(seed); generateLayout();
            bool seen[N][N]{};
            std::queue<Cell> q;
            q.push({1,1}); seen[1][1]=true;
            size_t count=0;
            constexpr int dx[]={1,-1,0,0}, dz[]={0,0,1,-1};
            while(!q.empty()) {
                auto [x,z]=q.front(); q.pop(); count++;
                if(!fits((x+.5f)*S,(z+.5f)*S)) {
                    std::cerr<<"Invalid cell at seed "<<seed<<"\n"; return 2;
                }
                for(int i=0;i<4;i++) {
                    int a=x+dx[i],b=z+dz[i];
                    if(isOpen(a,b) && !seen[b][a]) {
                        seen[b][a]=true; q.push({a,b});
                    }
                }
            }
            if(count!=cells.size() || fits(-1,-1) || ground(0)==ground(18*S)) {
                std::cerr<<"Layout validation failed at seed "<<seed<<"\n"; return 2;
            }
        }
        std::cout<<"Validated 200 layouts: connectivity, cell boundaries and slope.\n";
        return 0;
    }
    bool capture=argc>1 && std::string(argv[1])=="--capture";
    uint32_t seed=capture ? 73219u : uint32_t(std::chrono::system_clock::now().time_since_epoch().count());
    rng.seed(seed);
    std::cout<<"Layout seed "<<seed<<"\n";
    generateLayout(); buildMesh();
    if(!glfwInit()) { std::cerr<<"GLFW initialization failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win=glfwCreateWindow(1200,800,"Quiet Threshold",nullptr,nullptr);
    if(!win) { glfwTerminate(); std::cerr<<"Window creation failed\n"; return 1; }
    glfwMakeContextCurrent(win);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwTerminate(); std::cerr<<"GLAD initialization failed\n"; return 1;
    }
    fs::path shaderDir=fs::path("shaders");
    if(!fs::exists(shaderDir/"scene.vert")) shaderDir=fs::absolute(argv[0]).parent_path()/"shaders";
    auto sv=(shaderDir/"scene.vert").string(), sf=(shaderDir/"scene.frag").string();
    auto uv=(shaderDir/"ui.vert").string(), uf=(shaderDir/"ui.frag").string();
    Shader scene(sv.c_str(),sf.c_str()), overlay(uv.c_str(),uf.c_str());
    GLuint vao,vbo,uvao,uvbo;
    glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(Vertex),mesh.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,n)); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,material)); glEnableVertexAttribArray(2);
    glGenVertexArrays(1,&uvao); glGenBuffers(1,&uvbo);
    glBindVertexArray(uvao); glBindBuffer(GL_ARRAY_BUFFER,uvbo);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(UI),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(UI),(void*)(2*sizeof(float))); glEnableVertexAttribArray(1);
    Camera cam;
    placeCamera(cam,{1,1},0);
    activeCamera=&cam;
    glfwSetFramebufferSizeCallback(win,framebuffer);
    glfwGetFramebufferSize(win,&fw,&fh); framebuffer(win,fw,fh);
    if(!capture) {
        glfwSetInputMode(win,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
        glfwSetCursorPosCallback(win,mouse);
    }
    glEnable(GL_DEPTH_TEST);
    std::array<Cell,6> shots{};
    const std::array<Cell,6> anchors={{{1,1},{5,7},{7,9},{13,13},{3,15},{15,17}}};
    std::array<int,6> dirs{};
    for(int i=0;i<6;i++) {
        float best=std::numeric_limits<float>::max();
        for(auto c:cells) {
            float d=std::hypot(float(c[0]-anchors[i][0]),float(c[1]-anchors[i][1]));
            if(d<best) { best=d; shots[i]=c; }
        }
        constexpr int dx[]={1,-1,0,0},dz[]={0,0,1,-1};
        int longest=-1;
        for(int j=0;j<4;j++) {
            int length=0;
            while(isOpen(shots[i][0]+dx[j]*(length+1),shots[i][1]+dz[j]*(length+1))) length++;
            if(length>longest) { longest=length; dirs[i]=j; }
        }
    }
    if(capture) fs::create_directories("captures");
    double prev=glfwGetTime(), titleTime=prev;
    int frames=0,shot=0;
    while(!glfwWindowShouldClose(win)) {
        double now=glfwGetTime();
        float dt=std::min(float(now-prev),.05f); prev=now;
        if(capture) {
            placeCamera(cam,shots[shot],dirs[shot],shot==2?-10.0f:(shot==4?5.0f:0.0f));
            if(shot==1 || shot==3) cam.ProcessMouseMovement(300.0f,0);
            if(shot==2) {
                if(isOpen(shots[shot][0],shots[shot][1]+1)) cam.Yaw=90;
                else if(isOpen(shots[shot][0],shots[shot][1]-1)) cam.Yaw=-90;
                cam.ProcessMouseMovement(0,0);
            }
            if(shot==4 && !doorViews.empty()) {
                V target=point((shots[shot][0]+.5f)*S,(shots[shot][1]+.5f)*S);
                auto door=std::min_element(doorViews.begin(),doorViews.end(),
                    [&](const DoorView& a,const DoorView& b) {
                        return glm::length(a.position-target)<glm::length(b.position-target);
                    });
                cam.Position=door->position;
                cam.Yaw=glm::degrees(std::atan2(door->facing.z,door->facing.x));
                cam.Pitch=0;
                cam.ProcessMouseMovement(0,0);
            }
        }
        else {
            if(glfwGetKey(win,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(win,true);
            V f=glm::normalize(V(cam.Front.x,0,cam.Front.z));
            V r=glm::normalize(V(cam.Right.x,0,cam.Right.z)), move(0);
            if(glfwGetKey(win,GLFW_KEY_W)==GLFW_PRESS) move+=f;
            if(glfwGetKey(win,GLFW_KEY_S)==GLFW_PRESS) move-=f;
            if(glfwGetKey(win,GLFW_KEY_D)==GLFW_PRESS) move+=r;
            if(glfwGetKey(win,GLFW_KEY_A)==GLFW_PRESS) move-=r;
            if(glm::length(move)>0) {
                move=glm::normalize(move)*2.8f*dt;
                if(fits(cam.Position.x+move.x,cam.Position.z)) cam.Position.x+=move.x;
                if(fits(cam.Position.x,cam.Position.z+move.z)) cam.Position.z+=move.z;
                cam.Position.y=ground(cam.Position.z)+1.65f;
            }
        }
        glClearColor(.095f,.079f,.042f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); scene.use();
        scene.setMat4("view",cam.GetViewMatrix());
        scene.setMat4("projection",glm::perspective(glm::radians(65.0f),float(fw)/fh,.05f,65.0f));
        scene.setVec3("eye",cam.Position);
        std::vector<Lamp> near=lamps;
        std::sort(near.begin(),near.end(),[&](const Lamp& a,const Lamp& b) {
            return glm::length(a.p-cam.Position)<glm::length(b.p-cam.Position);
        });
        for(int i=0;i<6;i++) {
            Lamp l=i<int(near.size())?near[i]:Lamp{V(0),0};
            scene.setVec3("lights["+std::to_string(i)+"]",l.p);
            scene.setFloat("power["+std::to_string(i)+"]",l.power);
        }
        glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES,0,GLsizei(mesh.size()));
        glDisable(GL_DEPTH_TEST); overlay.use(); mapUI(cam);
        glBindVertexArray(uvao); glBindBuffer(GL_ARRAY_BUFFER,uvbo);
        glBufferData(GL_ARRAY_BUFFER,ui.size()*sizeof(UI),ui.data(),GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES,0,GLsizei(ui.size()));
        if(capture) {
            saveBMP(fs::path("captures")/("scene_"+std::to_string(shot+1)+".bmp"));
            if(++shot==6) { std::cout<<"Captured six scenes\n"; break; }
        }
        glfwSwapBuffers(win); glfwPollEvents();
        frames++;
        if(now-titleTime>=.5) {
            char title[180];
            std::snprintf(title,sizeof(title),"Quiet Threshold | %.0f FPS | (%.2f, %.2f, %.2f)",
                frames/(now-titleTime),cam.Position.x,cam.Position.y,cam.Position.z);
            glfwSetWindowTitle(win,title); frames=0; titleTime=now;
        }
    }
    glDeleteBuffers(1,&vbo); glDeleteBuffers(1,&uvbo);
    glDeleteVertexArrays(1,&vao); glDeleteVertexArrays(1,&uvao);
    glDeleteProgram(scene.ID); glDeleteProgram(overlay.ID);
    glfwDestroyWindow(win); glfwTerminate();
    return 0;
}
