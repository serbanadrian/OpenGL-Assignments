#pragma once
#include "Controls.hpp"
#include "SmokeTest.hpp"
#include <array>

namespace smoke {
inline void validateHousing(int w, int h)
{
    const Rect r = mirrorLayout(w,h);
    const auto frame = housingFor(r);
    const auto o = frame.outer;
    const int t = frame.thickness;
    if (!r.width) {
        require(!o.width && !o.height && !t, "Invalid fallback");
        return;
    }
    require(o.x >= 0 && o.y >= 0 && std::abs(w-o.width-2*o.x) <= 1 &&
            o.y+o.height == h-std::max(1,h/45) && o.width == r.width+2*t &&
            o.height == r.height+2*t && t >= 1 && frame.radius > 0 &&
            frame.radius <= r.height/2 && frame.radius+t <= o.height/2 &&
            r.width*3 == r.height*8, "Invalid housing layout");
    std::cout << "Housing " << o.width << "x" << o.height << " wall " << t
              << " radius " << frame.radius << "/" << frame.radius+t << '\n';
}

struct Region {
    int count = 0, changed = 0, maximum = 0;
    long long total = 0;
    void add(const unsigned char* actual, const unsigned char* expected)
    {
        int delta = 0;
        for (int c = 0; c < 3; ++c) {
            int d = std::abs(actual[c]-expected[c]);
            total += d;
            delta = std::max(delta,d);
        }
        ++count;
        changed += delta != 0;
        maximum = std::max(maximum,delta);
    }
    void report(const char* label, int limit) const
    {
        require(count > 0,"Empty region");
        std::cout << label << " n=" << count << " max=" << maximum
                  << " mean=" << double(total)/(3*count) << " changed=" << changed
                  << " (" << 100.*changed/count << "%)\n";
        require(maximum <= limit,"Refined region error");
    }
};

// CPU corner distances use the nearest point of the rectangle of arc centers.
// The shifted Classic readback is independently checked against CPU filtering.
inline void refinedFrame(const Scene& scene, const Framebuffer& target, const Mirror& mirror,
                         int w, int h, const std::string& name)
{
    const auto r = mirrorLayout(w,h);
    const auto frame = housingFor(r);
    const auto o = frame.outer;
    const int t = frame.thickness;
    if (r.height < 30) return;
    Camera camera;
    MirrorSettings settings;
    std::vector<float> z;
    auto draw = [&](std::string label) {
        renderFrame(scene,camera,target,mirror,settings,w,h,false);
        return readFrame(z,label.c_str(),w,h,false);
    };
    settings.visible = false;
    auto base = draw("");
    const auto depth = z;
    settings.visible = true;
    Image first;
    for (bool flip : {true,false}) {
        settings.flip = flip;
        settings.refined = false;
        const auto classic = draw("");
        settings.refined = true;
        const auto image = draw(flip ? name : name+"-plain");
        require(depth == z && !glIsEnabled(GL_BLEND) && state(GL_BLEND_SRC_RGB)==GL_ONE &&
                state(GL_BLEND_DST_RGB)==GL_ZERO && state(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD &&
                state(GL_DEPTH_WRITEMASK) && glIsEnabled(GL_DEPTH_TEST) &&
                !state(GL_VERTEX_ARRAY_BINDING) && !state(GL_TEXTURE_BINDING_2D) &&
                !state(GL_CURRENT_PROGRAM), "Depth or state changed");
        Region outside, corners, glass, wall, edge, rim;
        int innerPartial = 0, outerPartial = 0;
        for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
            const size_t k = 3*(size_t(y)*w+x);
            const auto pixel = &image[k];
            if (x<o.x || x>=o.x+o.width || y<o.y || y>=o.y+o.height) {
                outside.add(pixel,&base[k]);
                continue;
            }
            const double dx = std::max(0.,std::abs(x+0.5-o.x-o.width/2.)-r.width/2.+frame.radius);
            const double dy = std::max(0.,std::abs(y+0.5-o.y-o.height/2.)-r.height/2.+frame.radius);
            const double d = std::hypot(dx,dy)-frame.radius;
            if (d >= t+0.5) {
                corners.add(pixel,&base[k]);
                continue;
            }
            if (d <= -0.5) {
                glass.add(pixel,&classic[k+3*w*t]);
                continue;
            }
            if (d >= 0.5 && !flip)
                require(std::equal(pixel,pixel+3,&first[k]),"Flip changed housing");
            auto smooth = [](double u) {
                u = std::clamp(u,0.,1.);
                return u*u*(3-2*u);
            };
            const double v = (y+0.5-o.y)/o.height;
            const double shine = 0.16*(1-smooth(std::abs(d-t+1.5)/1.2))*smooth((v-0.65)/0.35);
            const double alpha = 1-smooth(d-t+0.5);
            const double mix = 1-smooth(d+0.5);
            const double low[] = {0.055,0.061,0.070}, high[] = {0.185,0.20,0.22};
            const double lip[] = {0.026,0.030,0.035};
            unsigned char expected[3];
            for (int c=0;c<3;++c) {
                double body = low[c]+(high[c]-low[c])*v+shine;
                body = lip[c]+(body-lip[c])*smooth((d-0.5)/1.5);
                double value = body*255;
                if (mix > 0) value += mix*(classic[k+3*w*t+c]-value);
                expected[c] = static_cast<unsigned char>(std::round(alpha*value+(1-alpha)*base[k+c]));
            }
            if (d < 0.5) {
                rim.add(pixel,expected);
                innerPartial += mix>0.15 && mix<0.85 && pixel[0]>10;
            } else if (d>t-0.5) {
                edge.add(pixel,expected);
                outerPartial += alpha>0.15 && alpha<0.85 && std::abs(pixel[0]-base[k])>2;
            } else {
                wall.add(pixel,expected);
            }
        }
        outside.report("Outside",0);
        corners.report("Corners",0);
        glass.report("Image vs Classic",1);
        wall.report("Body",1);
        rim.report("Inner AA",2);
        edge.report("Outer AA",2);
        std::cout << "Intermediate inner/outer " << innerPartial << "/" << outerPartial << '\n';
        require(innerPartial && outerPartial,"Missing edge coverage");
        if (flip) first = image;
        else require(first != image,"Image did not flip");
    }
}

#ifdef NDEBUG
inline void benchmark(const Scene& scene, const Framebuffer& target, const Mirror& mirror,int w,int h)
{
    constexpr int samples = 180;
    std::array<GLuint,3*samples> queries{};
    glGenQueries(GLsizei(queries.size()),queries.data());
    MirrorSettings modes[3];
    modes[0].refined = false;
    modes[2].visible = false;
    Camera camera;
    // Rotate order, omit swaps and retrieve results only after every submission.
    for (int i=-30;i<samples;++i) for (int j=0;j<3;++j) {
        int mode = (i+30+j)%3;
        if (i>=0) glBeginQuery(GL_TIME_ELAPSED,queries[mode*samples+i]);
        renderFrame(scene,camera,target,mirror,modes[mode],w,h,false);
        if (i>=0) glEndQuery(GL_TIME_ELAPSED);
    }
    for (int mode=0;mode<3;++mode) {
        std::array<GLuint64,samples> ns{};
        for (int i=0;i<samples;++i)
            glGetQueryObjectui64v(queries[mode*samples+i],GL_QUERY_RESULT,&ns[i]);
        std::sort(ns.begin(),ns.end());
        std::cout << "GPU mode " << mode << " median ms " << (ns[89]+ns[90])/2e6
                  << " p10 " << ns[17]/1e6 << " p90 " << ns[161]/1e6 << '\n';
    }
    glDeleteQueries(GLsizei(queries.size()),queries.data());
}
#endif

inline void validateRefinement(const Scene& scene,const Framebuffer& target,const Mirror& mirror,int w,int h)
{
    for (auto size : {glm::ivec2(1280,720),{1920,1080},{800,600},{2560,1080},
                      {600,900},{32,18},{1,1},{0,720},{1280,0},{1024,432}})
        validateHousing(size.x,size.y);
    refinedFrame(scene,target,mirror,w,h,"refined");
    Camera camera;
    MirrorSettings settings;
    require(settings.visible && settings.refined && settings.flip,"Wrong defaults");
    auto key = [&](int k) {
        handleKey(camera,settings,k,GLFW_PRESS);
        handleKey(camera,settings,k,GLFW_REPEAT);
    };
    PassCounts counts;
    auto frame = [&](bool preview=false) {
        renderFrame(scene,camera,target,mirror,settings,w,h,preview,&counts);
    };
    auto expect = [&](int rear,int forward,int overlay,int blit) {
        std::cout << "Passes " << counts.rear << "/" << counts.forward << "/"
                  << counts.overlay << "/" << counts.preview << '\n';
        require(counts.rear==rear && counts.forward==forward && counts.overlay==overlay &&
                counts.preview==blit,"Incorrect passes");
        counts = {};
    };
    std::vector<float> depth;
    auto capture = [&](const char* name, bool preview=false) {
        return readFrame(depth,name,w,h,false,preview);
    };
    auto ids = inspect(target,640,240);
    const auto stable = [&] {
        auto after = inspect(target,640,240);
        require(after.framebuffer == ids.framebuffer && after.depth == ids.depth &&
                after.color == ids.color,"Attachment replaced");
    };
    renderFrame(scene,camera,target,mirror,settings,0,h,false,&counts);
    renderFrame(scene,camera,target,mirror,settings,w,0,true,&counts);
    expect(0,0,0,0);
    frame();
    auto initial = capture("");
    expect(1,1,1,0);
    key(GLFW_KEY_M);
    frame();
    camera.position.x += 1;
    frame();
    camera.yaw += 15;
    frame();
    camera.pitch += 10;
    frame();
    key(GLFW_KEY_F);
    key(GLFW_KEY_B);
    frame();
    frame();
    expect(0,6,0,0);
    stable();
    key(GLFW_KEY_M);
    require(settings.visible && !settings.flip && !settings.refined,"Hidden settings lost");
    frame();
    const auto restored = capture("first-restored");
    expect(1,1,1,0);
    Framebuffer fresh(640,240);
    renderRear(scene,camera,fresh);
    beginWindow(w,h);
    renderForward(scene,camera,w,h);
    mirror.draw(fresh.texture(),w,h,mirrorLayout(w,h),settings);
    compare(restored,capture("restored-reference"),0);
    key(GLFW_KEY_M);
    key(GLFW_KEY_R);
    require(!settings.flip && !settings.refined && !settings.visible,"Reset changed settings");
    frame(true);
    auto preview = capture("raw-preview",true);
    key(GLFW_KEY_B);
    key(GLFW_KEY_F);
    key(GLFW_KEY_M);
    frame(true);
    compare(preview,capture("",true),0);
    expect(2,0,0,2);
    camera.yaw += 20;
    frame();
    require(capture("refined-rotated") != initial,"Stale rotation");
    key(GLFW_KEY_R);
    frame();
    compare(initial,capture("refined-reset"),0);
    expect(2,2,2,0);
    for (int i=0;i<20;++i) {
        key(GLFW_KEY_M);
        frame();
        key(GLFW_KEY_B);
        key(GLFW_KEY_M);
        frame();
    }
    expect(20,40,20,0);
    compare(initial,capture(""),0);
    stable();
#ifdef NDEBUG
    benchmark(scene,target,mirror,w,h);
#endif
    require(glGetError()==GL_NO_ERROR,"Refinement GL error");
}
} // namespace smoke
