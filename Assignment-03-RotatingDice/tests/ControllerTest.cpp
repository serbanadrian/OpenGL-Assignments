#include "SmokeTest.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

double checkAngles(const DiceController& c, double x, double y)
{
    const double error = std::max(std::abs(std::remainder(c.x()-x,360.0)),
                                  std::abs(std::remainder(c.y()-y,360.0)));
    check(error < 1e-7 && std::abs(c.x())<=180 && std::abs(c.y())<=180, "Angle mismatch");
    return error;
}
} // namespace

void validateController()
{
    DiceController c;
    checkAngles(c,24,-34);
    check(c.distance()==10.6 && c.automatic(),"Initial state");
    for (int fps : {30,60,144}) {
        DiceController timed;
        for (int i=0; i<fps*16; ++i) timed.update(1.0/fps);
        double error = checkAngles(timed,408,638);
        std::cout << fps << " fps at 16s: " << timed.x() << "," << timed.y()
                  << " max error " << error << " degrees\n";
    }
    for (double dt : {0., -1., std::numeric_limits<double>::quiet_NaN(),
                      std::numeric_limits<double>::infinity()}) c.update(dt);
    checkAngles(c,24,-34);
    for (double dt : {0.003,0.017,0.051,0.029}) c.update(dt);
    checkAngles(c,26.4,-29.8);
    c.update(20);
    checkAngles(c,28.8,-25.6);
    c.toggle();
    for (int i=0; i<1000; ++i) c.update(0.1);
    checkAngles(c,28.8,-25.6);
    c.update(0.1,{true,false,true,false});
    checkAngles(c,37.8,-34.6);
    c.update(0.1,{true,true,true,true});
    c.update(0.1);
    checkAngles(c,37.8,-34.6);
    c.zoom(1);
    check(std::abs(c.distance()-9.8)<1e-9,"Zoom direction");
    c.zoom(100);
    check(c.distance()==6.5,"Near limit");
    checkAngles(c,37.8,-34.6);
    c.reset();
    c.update(0.1,{true,false,false,true});
    checkAngles(c,24,-34);
    check(!c.automatic() && c.distance()==10.6,"Paused reset");
    c.toggle();
    c.update(0.05);
    checkAngles(c,25.2,-31.9);
    c.update(0.1,{false,true,false,true});
    checkAngles(c,18.6,-18.7);
    c.update(0.1,{true,true,true,true});
    checkAngles(c,21,-14.5);
    c.zoom(-100);
    check(c.distance()==18,"Far limit");
    c.reset();
    c.update(0.1,{true,false,true,false});
    checkAngles(c,24,-34);
    check(c.automatic() && c.distance()==10.6,"Active reset");

    // 10,800 seconds including many complete turns.
    for (int i=0; i<108000; ++i) c.update(0.1);
    double error = checkAngles(c,24,-34);
    const auto model = presentation(1280,720,c).model;
    const auto basis = glm::mat3(model);
    check(model[3]==glm::vec4(0,0,0,1) && std::abs(glm::determinant(basis)-1)<1e-5,
          "Model drift");
    for (int i=0;i<3;++i)
        check(glm::length((glm::transpose(basis)*basis)[i]-glm::mat3(1)[i])<1e-5,
              "Model basis no longer orthonormal");
    std::cout << "3h circular error " << error << " determinant " << glm::determinant(basis) << '\n';
    for (auto size : {glm::ivec2(0,720), {1280,0}}) {
        try {
            presentation(size.x,size.y,c);
            check(false,"Invalid drawable accepted");
        } catch (const std::invalid_argument&) {}
    }
    c.zoom(100);
    const auto narrow = presentation(1,1000,c);
    check(std::isfinite(narrow.eye.z) && narrow.eye.z>50 && c.distance()==6.5 &&
          presentation(1280,720,c).eye.z==6.5f,"Zoom lost during resize");
    for (int i=0;i<60;++i) {
        c.update(0.1);
        auto view=presentation(1,1000,c);
        for (int x : {-1,1}) for (int y : {-1,1}) for (int z : {-1,1}) {
            auto clip=view.projection*view.view*view.model*glm::vec4(x,y,z,1);
            check(glm::abs(clip.x)<clip.w && glm::abs(clip.y)<clip.w &&
                  glm::abs(clip.z)<clip.w,"Narrow projection clipped");
        }
    }
    std::cout << "Controller checks passed including 1x1000 projection math\n";
}
