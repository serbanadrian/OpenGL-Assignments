#include "SmokeTest.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

// Rows run bottom to top. Independent of the shader's odd/even selection.
struct Expected {
    glm::vec3 normal, right, up;
    const char* grid;
};
const Expected faces[] = {
    {{0,0,1},  {1,0,0},  {0,1,0},  "....X...."},
    {{0,1,0},  {1,0,0},  {0,0,-1}, "X.......X"},
    {{1,0,0},  {0,0,-1}, {0,1,0},  "X...X...X"},
    {{-1,0,0}, {0,0,1},  {0,1,0},  "X.X...X.X"},
    {{0,-1,0}, {1,0,0},  {0,0,1},  "X.X.X.X.X"},
    {{0,0,-1}, {-1,0,0}, {0,1,0},  "X.XX.XX.X"}
};

void geometry(const Dice& dice)
{
    require(glIsVertexArray(dice.arrayId()) && glIsBuffer(dice.bufferId()), "Missing geometry");
    glBindVertexArray(dice.arrayId());
    GLint integer = 0, bytes = 0;
    glGetVertexAttribiv(3,GL_VERTEX_ATTRIB_ARRAY_INTEGER,&integer);
    glBindBuffer(GL_ARRAY_BUFFER,dice.bufferId());
    glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&bytes);
    std::array<Vertex,36> vertices;
    require(integer && bytes == sizeof(vertices), "Incorrect integer input or vertex count");
    glGetBufferSubData(GL_ARRAY_BUFFER,0,bytes,vertices.data());
    glBindBuffer(GL_ARRAY_BUFFER,0);
    glBindVertexArray(0);
    int counts[6]{}, corners[6]{};
    for (const auto& v : vertices) {
        const int id = v.face-1;
        require(id>=0 && id<6, "Invalid ID");
        const auto& f = faces[id];
        require(f.normal == -faces[5-id].normal && f.normal == v.normal, "Incorrect face normal");
        require(glm::abs(v.position)==glm::vec3(1) && glm::dot(v.position,v.normal)==1,
                "Invalid cube bounds");
        const glm::vec2 uv(glm::dot(v.position,f.right),glm::dot(v.position,f.up));
        require(v.uv == (uv+1.f)*0.5f, "Incorrect UV orientation");
        corners[id] |= 1 << (int(v.uv.x)+2*int(v.uv.y));
        ++counts[id];
    }
    for (int i=0; i<36; i+=3) {
        const auto& a=vertices[i];
        const auto& b=vertices[i+1];
        const auto& c=vertices[i+2];
        require(a.face==b.face && b.face==c.face &&
                glm::cross(b.position-a.position,c.position-a.position)==4.f*a.normal,
                "Degenerate or reversed triangle");
    }
    for (int i=0; i<6; ++i) require(counts[i]==6 && corners[i]==15,"Incomplete face");
    std::cout << "VBO: 36 vertices, 12 CCW triangles, 6 IDs, 6 vertices and 4 UV corners each\n";
}

struct Frame {
    int w,h;
    std::vector<unsigned char> rgb;
    std::vector<float> depth;
};

Frame capture(const Dice& dice, const Shader& shader, const View& view, int w, int h,
              const std::string& name)
{
    renderDice(dice,shader,view,w,h);
    Frame f{w,h,std::vector<unsigned char>(size_t(w)*h*3),std::vector<float>(size_t(w)*h)};
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,f.rgb.data());
    glReadPixels(0,0,w,h,GL_DEPTH_COMPONENT,GL_FLOAT,f.depth.data());
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    require(glGetError()==GL_NO_ERROR,"GL error during capture");
    std::ofstream out("build/phase1/"+name+".ppm",std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << "P6\n" << w << " " << h << "\n255\n";
    for (int y=h-1;y>=0;--y)
        out.write(reinterpret_cast<const char*>(f.rgb.data()+size_t(y)*w*3),w*3);
    out.close();
    return f;
}

std::vector<glm::vec2> centers(const Expected& face)
{
    std::vector<glm::vec2> points;
    for (int i=0;i<9;++i)
        if (face.grid[i]=='X') points.emplace_back((1+i%3)*0.25f,(1+i/3)*0.25f);
    return points;
}

int checkPips(const Frame& frame, int id, int side)
{
    const auto points=centers(faces[id-1]);
    struct Disk {
        int count=0, left=10000, right=0, bottom=10000, top=0, aa=0;
        double x=0,y=0;
    };
    std::vector<Disk> disks(points.size());
    const float radius=0.095f*side;
    int bodyMin=255, coreMax=0, seamDelta=0;
    for (int y=0;y<side;++y) for (int x=0;x<side;++x) {
        const int k=((frame.h-side)/2+y)*frame.w+(frame.w-side)/2+x;
        require(frame.depth[k]<1,"Gap in face or triangle seam");
        const int value=frame.rgb[3*k];
        float distance=1e6f;
        size_t closest=0;
        for (size_t j=0;j<points.size();++j) {
            float d=glm::length(glm::vec2(x+0.5f,y+0.5f)-points[j]*float(side));
            if (d<distance) { distance=d; closest=j; }
        }
        auto& disk=disks[closest];
        if (distance<radius-1) {
            require(value<35,"Missing pip interior");
            coreMax=std::max(coreMax,value);
        } else if (distance>radius+1) {
            require(value>120,"Unexpected dark body pixel");
            bodyMin=std::min(bodyMin,value);
        } else if (value>35 && value<120) ++disk.aa;
        // Across the shared triangle edge, skip the intended pip transitions.
        if (x==y && x>0 && x<side-1 && std::abs(distance-radius)>3) {
            for (int step : {-1,1})
                seamDelta=std::max(seamDelta,std::abs(value-frame.rgb[3*(k+step)]));
        }
        if (value<85) {
            ++disk.count;
            disk.x+=x+0.5;
            disk.y+=y+0.5;
            disk.left=std::min(disk.left,x);
            disk.right=std::max(disk.right,x);
            disk.bottom=std::min(disk.bottom,y);
            disk.top=std::max(disk.top,y);
        }
    }
    require(seamDelta<=3,"Triangle seam discontinuity");
    int found=0, edges=0;
    std::cout << "Face " << id << " centers";
    for (size_t j=0;j<disks.size();++j) {
        const auto& d=disks[j];
        require(d.count>0 && d.aa>=8,"Missing pip or antialiasing");
        const double r=std::sqrt(d.count/3.141592653589793);
        const double x=d.x/d.count, y=d.y/d.count;
        require(std::abs(x-points[j].x*side)<1 && std::abs(y-points[j].y*side)<1 &&
                std::abs(r-radius)<1 && std::abs(d.right-d.left+1-2*radius)<=2 &&
                std::abs(d.top-d.bottom+1-2*radius)<=2, "Incorrect center, area or diameter");
        edges+=d.aa;
        ++found;
        std::cout << " (" << x/side << "," << y/side << ") r=" << r;
    }
    std::cout << " count=" << found << " AA=" << edges << " core max=" << coreMax
              << " body min=" << bodyMin << " seam=" << seamDelta << '\n';
    require(found==id,"Incorrect pip count");
    return found;
}

void checkView(const Frame& f, const View& view, bool alternate)
{
    int left=f.w, right=0, bottom=f.h, top=0, covered=0;
    for (int y=0;y<f.h;++y) for (int x=0;x<f.w;++x) {
        const int k=y*f.w+x;
        if (f.depth[k]>=1) {
            require(std::abs(f.rgb[k*3]-46)<=1 && std::abs(f.rgb[k*3+1]-71)<=1 &&
                    std::abs(f.rgb[k*3+2]-71)<=1,"Background color changed");
            continue;
        }
        ++covered;
        left=std::min(left,x);
        right=std::max(right,x);
        bottom=std::min(bottom,y);
        top=std::max(top,y);
    }
    const float fraction=float(top-bottom+1)/std::min(2*f.w,f.h);
    std::cout << f.w << "x" << f.h << " bounds " << left << "," << bottom << ".."
              << right << "," << top << " depth pixels " << covered << " height "
              << 100.f*(top-bottom+1)/f.h << "%\n";
    require(covered>0 && left>0 && bottom>0 && right<f.w-1 && top<f.h-1 &&
            fraction>=0.25f && fraction<=0.4f &&
            std::abs(left+right+1-f.w)<f.w*0.06 && std::abs(bottom+top+1-f.h)<f.h*0.06,
            "Clipped, off-center or incorrectly sized die");
    require(std::abs(view.projection[0][0]*f.w-view.projection[1][1]*f.h)<0.01f,
            "Incorrect projection aspect");

    const auto mvp=view.projection*view.view*view.model;
    int darkest=255, brightest=0;
    for (int id=1;id<=6;++id) {
        const auto& face=faces[id-1];
        const bool visible=alternate ? id>=4 : id<=3;
        auto sample = [&](float u,float v) {
            auto pos=face.normal+face.right*(2*u-1)+face.up*(2*v-1);
            auto clip=mvp*glm::vec4(pos,1);
            int x=int((clip.x/clip.w+1)*f.w/2), y=int((clip.y/clip.w+1)*f.h/2);
            require(x>=0 && x<f.w && y>=0 && y<f.h,"Projected point outside drawable");
            int k=y*f.w+x;
            const float delta=0.5f*(clip.z/clip.w+1)-f.depth[k];
            require(visible ? std::abs(delta)<0.00025f : delta>0.00025f,
                    "Unexpected surface depth or hidden face visible");
            return int(f.rgb[k*3]);
        };
        if (!visible) {
            sample(0.5f,0.5f);
            continue;
        }
        int body=sample(0.5f,0.36f);
        require(body>75,"Unlit body");
        darkest=std::min(darkest,body);
        brightest=std::max(brightest,body);
        for (auto uv : centers(face))
            require(sample(uv.x,uv.y)<40,"Missing perspective pip");
        std::cout << "Visible face " << id << " body red=" << body << '\n';
    }
    require(brightest-darkest>=35,"Insufficient lighting contrast");
}
} // namespace

void validateDice(GLFWwindow* window, const Dice& dice, const Shader& shader)
{
    geometry(dice);
    std::filesystem::create_directories("build/phase1");
    int w,h,windowWidth,windowHeight;
    glfwGetWindowSize(window,&windowWidth,&windowHeight);
    glfwGetFramebufferSize(window,&w,&h);
    auto view=presentation(w,h);
    checkView(capture(dice,shader,view,w,h,"default"),view,false);
    view.model=glm::rotate(glm::rotate(glm::mat4(1),glm::radians(-24.f),glm::vec3(1,0,0)),
                           glm::radians(146.f),glm::vec3(0,1,0));
    checkView(capture(dice,shader,view,w,h,"alternate"),view,true);

    // One world unit spans side/2 pixels on both axes.
    const int side=std::min(480,std::min(w,h)/4*3)/8*8;
    require(side>=160,"Need a larger drawable for pip tests");
    const float sx=float(w)/side, sy=float(h)/side;
    view.projection=glm::ortho(-sx,sx,-sy,sy,0.1f,50.f);
    int total=0;
    for (int id=1;id<=6;++id) {
        const auto& face=faces[id-1];
        view.model=glm::mat4(glm::transpose(glm::mat3(face.right,face.up,face.normal)));
        const auto frame=capture(dice,shader,view,w,h,"face-"+std::to_string(id));
        total+=checkPips(frame,id,side);
    }
    require(total==21,"Incorrect total");
    std::cout << "Total " << total << " pips on " << side << " pixel faces\n";
    for (auto size : {glm::ivec2(800,600), {600,900}}) {
        glfwSetWindowSize(window,size.x,size.y);
        glfwPollEvents();
        glfwGetFramebufferSize(window,&w,&h);
        require(w>0 && h>0,"Empty resized drawable");
        view=presentation(w,h);
        auto name="resize-"+std::to_string(w)+"x"+std::to_string(h);
        checkView(capture(dice,shader,view,w,h,name),view,false);
        glfwSwapBuffers(window);
    }
    glfwSetWindowSize(window,windowWidth,windowHeight);
    glfwPollEvents();
}
