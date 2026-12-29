// The same three lines, a button and six hearts, on a whole picture of the land.
#include "game/play/letters.h"
#include "core/png.h"

#include <fstream>
#include <iterator>
#include <string>

namespace {
using namespace reclaim;
using beyond::Pixels;

double unit(double a) { return std::clamp(a,0.0,1.0); }
double soft(double a) { const double t=unit(a); return t*t*(3-2*t); }
double sq(double x) { return x*x; }
double light(double x, double y) { return std::exp(-sq(x)-sq(y)); }
int mix(int from, int to, double by) {
    int colour = 0;
    for (int shift : {0,8,16}) {
        int a = (from >> shift) & 255, b = (to >> shift) & 255;
        colour |= static_cast<int>(a + unit(by) * (b-a) + 0.5) << shift;
    }
    return colour;
}

class Study {
public:
    Study(Pixels& picture, Face face) : picture_(picture), face_(face), scale_(picture.height / 480.0) {}
    void show();
private:
    template<class Draw>
    void part(double cx, double cy, double w, double h, Draw draw) {
        const double s = scale_;
        for (int j=std::max(0,static_cast<int>((cy-h)*s)); j<std::min(picture_.height,static_cast<int>((cy+h)*s+1)); j++) {
            for (int i=std::max(0,static_cast<int>((cx-w)*s)); i<std::min(picture_.width,static_cast<int>((cx+w)*s+1)); i++) {
                auto* pixel = picture_.rgba.data() + static_cast<size_t>(j*picture_.width+i)*4;
                const auto paint = [&](int colour, double opacity) {
                    const double a = unit(opacity);
                    for (int k=0;k<3;k++) pixel[k] = static_cast<uint8_t>(pixel[k]*(1-a)+a*((colour>>(16-8*k))&255)+0.5);
                };
                draw((i+0.5)/s-cx,(j+0.5)/s-cy,paint);
            }
        }
    }
    void text(std::string_view words, double cx, double cy, double high, Face face, int colour, double weight = 0);
    void heart(double x, double y, double radius, bool full);
    void button(double x, double y);
    void paper(double x, double y);
    void slate(double x, double y);
    void shade(double x, double y);
    Pixels& picture_;
    Face face_;
    double scale_;
};

void Study::text(std::string_view words, double cx, double cy, double high, Face face, int colour, double weight) {
    Letters pen(face);
    const double s = scale_*high/10;
    const double width = pen.write(words)*s;
    const double x = cx*scale_ - width/2, y = cy*scale_ - 5*s;
    const int w = static_cast<int>(width+12*s+8), h = static_cast<int>(20*s+8);
    const int left = static_cast<int>(x-5*s-3), top = static_cast<int>(y-3*s-3);
    std::vector<double> mask(static_cast<size_t>(w*h));
    for (const Stroke& line : pen.lines) {
        const double ax = x + s*line.x - left, ay = y+s*line.y-top;
        const double dx = (line.to_x-line.x)*s, dy = (line.to_y-line.y)*s, length = dx*dx+dy*dy;
        const double r = line.radius*s + weight*scale_;
        for (int j=std::max(0,static_cast<int>(ay+std::min(dy,0.)-r-1)); j<std::min(h,static_cast<int>(ay+std::max(dy,0.)+r+2)); j++) {
            for (int i=std::max(0,static_cast<int>(ax+std::min(dx,0.)-r-1)); i<std::min(w,static_cast<int>(ax+std::max(dx,0.)+r+2)); i++) {
                const double u=i+0.5-ax, v=j+0.5-ay, t=length > 0 ? unit((u*dx+v*dy)/length) : 0;
                double& a = mask[static_cast<size_t>(j*w+i)];
                a = std::max(a,unit(0.5+r-std::hypot(u-dx*t,v-dy*t)));
            }
        }
    }
    for (int j=0;j<h;j++) for(int i=0;i<w;i++) {
        const double a = mask[static_cast<size_t>(j*w+i)];
        if (a == 0 || left+i<0 || top+j<0 || left+i>=picture_.width || top+j>=picture_.height) continue;
        auto* pixel = picture_.rgba.data()+static_cast<size_t>((top+j)*picture_.width+left+i)*4;
        for (int k=0;k<3;k++) pixel[k] = static_cast<uint8_t>(pixel[k]*(1-a)+a*((colour>>(16-8*k))&255)+0.5);
    }
}

void Study::heart(double cx, double cy, double radius, bool full) {
    const bool ink=face_==Face::kInk, cut=face_==Face::kStone;
    const double px=radius*scale_;
    part(cx,cy,1.8*radius,1.8*radius,[&](double u,double v,auto paint) {
        const double x=u/radius, y=v/radius, a=std::abs(x);
        const auto heart_at=[](double across, double down) {
            const double b=std::abs(across);
            // The line meets the round lobe on its tangent. On the inside it ends at the notch.
            const double arc = 0.53 - std::hypot(b - 0.47, down + 0.33);
            if (b < 0.47 && down > -0.575 - 0.52 * b) return std::min(std::hypot(b, down + 0.575), (0.89 - b - down) * 0.707);
            if (b < 0.47 || down < b - 0.8) {
                return arc;
            }
            return (0.89 - b - down) * 0.707;
        };
        const double edge=heart_at(x,y);
        paint(0x190f20,0.57*soft((heart_at(x-0.06,y-0.17)+0.41)*2.5));
        paint(0x271822,unit((edge+0.12)*px+0.5));
        paint(mix(ink?0xffefbf:0xffdd85,ink?0x9a562e:0x9d5021,0.47+y*0.68+x*0.25),unit(edge*px+0.5));
        int colour=mix(0xff6642,0xa01429,0.44+y*0.74+x*0.29);
        if (ink) colour=mix(0xf66135,0xb32c1c,0.43+y*0.54+x*0.32);
        if (cut) {
            colour= y>0.08 && a<0.44-y*0.6 ? 0xf64b2a : x>0.32 ? 0x9c1020 : y < -0.42 ? 0xff8046 : x+y< -0.15 ? 0xea3831 : 0xbd1726;
        }
        if (!cut) {
            colour = mix(colour,0x651327,0.64*soft((0.39-edge)*4.5));
            colour = mix(colour,0xff8844,0.58*light((x+0.15)/0.48,(y+0.14)/0.48));
        }
        if (!full) colour=mix(0x261726,0x68423a,0.52+y*0.62);
        paint(colour,unit((edge-(cut?0.17:0.115))*px+0.5));
        if (full) {
            paint(0xffedb5,(cut?0.98:0.85)*soft(1.6-sq((x+0.49)/0.18)-sq((y+0.49+0.36*(x+0.49))/0.102)));
            paint(0xffac54,0.65*light((x-0.3)/0.16,(y+0.39)/0.15));
        }
    });
}

void Study::button(double cx, double cy) {
    const bool ink=face_==Face::kInk, cut=face_==Face::kStone;
    const double r=cut ? 15 : 16;
    part(cx,cy,26,26,[&](double x,double y,auto paint) {
        const double d=std::hypot(x,y);
        const auto circle=[&](double size){ return unit(0.5+(size-d)*scale_); };
        paint(0x0d0e18,0.69*soft((r+8-std::hypot(x-1,y-3))/8));
        paint(0x271426,circle(r+1.4));
        paint(mix(0xffecad,0x9a5229,(y+r)/(2*r)),circle(r));
        paint(0x321f26,circle(r-1.6));
        paint(mix(ink ? 0xb74023 : cut ? 0x50302b : 0xe34927,cut ? 0x191d25 : 0x8c1f24,(y+r)/(2*r)),circle(r-3));
        paint(0xffdd95,0.32*light(x/7,(y+8)/2.5));
    });
    text("B",cx-0.1,cy,13,Face::kRound,0xfff6d8);
}

void Study::paper(double cx, double cy) {
    part(cx,cy,210,76,[&](double x,double y,auto paint) {
        const double a=std::abs(x);
        const double bend=1.6*std::sin(x*0.024)+0.9*std::cos(x*0.047);
        const double grain=std::sin(2.3*x+1.6*y)*std::sin(1.75*y-1.6*x);
        const double side=172-a-0.7*std::sin(y*0.49)-std::abs(y)*0.13;
        const double edge=std::min(side,51-std::abs(y+bend)-0.25*std::sin(x*0.68))+grain*0.47;
        paint(0x211323,0.54*soft((edge+13+y*0.072)/13));
        paint(0x5d301a,unit((edge+1.4)*scale_));
        const double weather=0.038*grain+0.028*std::sin(y*3+x*0.01)+0.16*sq(x/168)+0.19*sq(y/52)+0.35*std::exp(-std::abs(edge)*0.5);
        paint(mix(0xffefc6,0xc17b35,weather),unit(edge*scale_));
        paint(0x924626,0.64*unit(1.1-std::abs(edge-4))*soft((side-7)/15));
        const double curl=std::abs(x)-142;
        const double leaf=std::hypot(0.77*curl+0.64*y, (0.77*y-0.64*curl)*2.9);
        paint(0x9b4724,0.8*unit(7-leaf));
        paint(0x9b4724,0.64*unit(1.6-std::hypot(curl,y-12)));
        paint(0x9b4724,0.64*unit(1.6-std::hypot(curl,y+12)));
    });
}

void Study::slate(double cx, double cy) {
    part(cx,cy,285,88,[&](double x,double y,auto paint) {
        const double a=std::abs(x), b=std::abs(y);
        const double edge=std::min({209-a,52-b,248-a-b});
        paint(0x100e19,0.63*soft((edge+13+0.06*y)/13));
        paint(0x150f18,unit((edge+1)*scale_));
        paint(mix(0x172b32,0x183f40,0.5+0.24*std::cos(x*0.023)+0.24*std::sin(y*0.04)),0.96*unit(edge*scale_));
        const double glint=0.42*std::sin(0.025*x-0.055*y)+0.55;
        const int gold=mix(0xad6b2b,0xffe29c,glint);
        paint(gold,unit((1.1-std::abs(edge-2))*scale_));
        paint(gold,0.58*unit((0.82-std::abs(edge-5))*scale_));
        const double tip=std::abs(y)+std::abs(a-188)*1.6;
        paint(gold,unit((9-tip)*scale_));
        paint(0x1d3035,unit((4-tip)*scale_));
        paint(gold,unit((1.1-std::abs(a-188))*scale_)*unit(31-b)*unit(b-12));
    });
}

void Study::shade(double cx,double cy) {
    part(cx,cy,picture_.width/scale_,135,[&](double x,double y,auto paint) {
        paint(0x15121e,0.61*soft((y+115)/111));
        paint(0x130d1c,0.48*light(x/191,y/63));
    });
}

void Study::show() {
    const double center=picture_.width/scale_*0.5;
    const bool ink=face_==Face::kInk, cut=face_==Face::kStone;
    const double cy=402;
    if (ink) paper(center,cy);
    else if (cut) slate(center,cy);
    else shade(center,cy);
    double y=cy-26;
    for (const char* line : {"The path first. Every day.", "Put your ear on the step.", "What do you hear?"}) {
        const double high=cut ? 13.5 : ink ? 13.8 : 14.4;
        if (!ink) text(line,center,y+1.3,high,face_,0x0d101c,cut?0.6:1.2);
        text(line,center,y,high,face_,ink?0x402420:cut?0xffe2a2:0xfff2d5);
        y+=25;
    }
    for (int i=0;i<6;i++) heart(28+i*22,27,9.3,i<5);
    button(center*2-36,437);
}

}  // namespace

int main(int argc,char** argv) {
    if (argc < 2) return 1;
    for (int i=1;i<argc;i++) {
        std::string path=argv[i];
        std::ifstream in(path,std::ios::binary);
        std::vector<uint8_t> data(std::istreambuf_iterator<char>(in),{});
        Pixels source;
        if (!beyond::read_png({data.data(),data.size()},source)) return 1;
        for (auto face : {Face::kInk,Face::kStone,Face::kRound}) {
            Pixels result=source;
            Study(result,face).show();
            const auto png=beyond::write_png(result);
            const std::string name=face==Face::kInk?"ink":face==Face::kStone?"carved":"round";
            std::ofstream out(path.substr(0,path.size()-4)+"-"+name+".png",std::ios::binary);
            out.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));
            if (!out) return 1;
        }
    }
}
