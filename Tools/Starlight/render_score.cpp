// Offline synthesizer for the Starlight score and effects. C++17, no third-party libraries.
// Pass an output directory as argv[1]. Re-run import_score.py in Unreal after rendering.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>

namespace {
constexpr int rate = 44100;
constexpr double tau = 6.283185307179586;
constexpr double beat = 60.0 / 90.0;
double hz(double m) { return 440 * std::exp2((m-69)/12); }
double sat(double x) { return std::clamp(x,0.,1.); }
double smooth(double t) { t=sat(t); return t*t*(3-2*t); }
std::mt19937 rng(580);
double rnd() { return double(rng())/rng.max(); }
struct Frame { float l=0,r=0; };
struct Track {
    std::vector<Frame> samples;
    bool cycle;
    Track(double sec, bool loop=false) : samples(size_t(std::llround(sec*rate))), cycle(loop) {}
    template<class Fn>
    void voice(double time,double len,double level,double pan,Fn fn) {
        const int size=int(samples.size());
        int pos=(int(std::round(time*rate))+size)%size;
        const double l=level*std::sqrt(1-pan), r=level*std::sqrt(1+pan);
        for(int i=0; i<int(len*rate); i++){
            if(pos==size){ if(!cycle) break; pos=0; }
            double t=double(i)/rate;
            double y=fn(t)*sat(t*1500)*smooth((len-t)/.012);
            samples[pos].l+=float(l*y); samples[pos++].r+=float(r*y);
        }
    }
    void chime(double time,int note,double volume,double pan,double duration=2.8,double metal=.18) {
        const double w=tau*hz(note);
        voice(time,duration,volume,pan,[=](double t){
            const double a=t/duration, p=w*t;
            return (1-std::exp(-170*t))*std::exp(-4.6*a)*
                (std::sin(p+.38*std::sin(2*p)*std::exp(-12*t))+
                 metal*std::sin(2.004*p)*std::exp(-3*a)+
                 .6*metal*std::sin(3.98*p)*std::exp(-11*a));
        });
    }
    void noise(double time,double len,double level,double pan,double slow,double fast,double decay) {
        double lo=0,hi=0;
        voice(time,len,level,pan,[&](double t){
            const double n=rnd()*2-1;
            lo+=slow*(n-lo); hi+=fast*(n-hi);
            return (hi-lo)*std::exp(-decay*t/len);
        });
    }
    // Wrap delay taps on the music loops so tails from the last bar cross the seam.
    void space(double amount) {
        const auto dry=samples;
        const int n=int(samples.size());
        const double taps[]={.047,.082,.121,.179,.241,.334,.501,.667,.981,1.346};
        for(int i=0;i<10;i++){
            int d=int(taps[i]*rate);
            if(d>=n) continue;
            const float gain=float(amount*(i==6?.22:.115)*std::exp(-taps[i]*1.45));
            for(int j=cycle?0:d; j<n;j++){
                const Frame src=dry[j<d ? j-d+n : j-d];
                samples[j].l+=(i%2?src.l:src.r)*gain;
                samples[j].r+=(i%2?src.r:src.l)*gain;
            }
        }
    }
    void write(const std::filesystem::path& root,const char* name,double target,double limit=.76) {
        double sum=0,peak=.00001;
        for(auto f:samples){
            sum+=f.l*f.l+f.r*f.r;
            peak=std::max(peak,double(std::max(std::abs(f.l),std::abs(f.r))));
        }
        const double scale=std::min(target/std::sqrt(sum/(2*samples.size())),limit/peak);
        std::ofstream out(root/(std::string(name)+".wav"),std::ios::binary);
        auto bytes=[&](uint32_t v,int n=4){ for(int i=0;i<n;i++) out.put(char(v>>(8*i))); };
        const uint32_t size=uint32_t(samples.size()*4);
        out<<"RIFF"; bytes(36+size); out<<"WAVEfmt "; bytes(16); bytes(1,2); bytes(2,2);
        bytes(rate);bytes(rate*4);bytes(4,2);bytes(16,2);out<<"data";bytes(size);
        for(size_t i=0;i<samples.size();i++){
            double env=cycle?1.:smooth((samples.size()-i)/(.046*rate));
            for(float x:{samples[i].l,samples[i].r}) bytes(uint16_t(std::lround(x*scale*env*32767)),2);
        }
        if(!out) throw std::runtime_error(name);
        std::cout<<name<<"  "<<samples.size()/double(rate)<<" s"<<std::endl;
    }
};

struct Chord {int bass; int keys[5];};
// Dmaj9, A/C#, Bm7, Gmaj9, Em9, F#m7, Asus, D/F#, Bm9
constexpr Chord chords[]={
    {38,{54,57,61,64,69}}, {37,{52,57,59,64,69}}, {35,{50,54,57,62,66}},
    {31,{50,55,59,62,69}}, {40,{55,59,62,66,71}}, {30,{52,57,61,66,69}},
    {33,{52,57,62,64,71}}, {30,{50,57,62,64,69}}, {35,{54,57,61,62,66}}
};

void score(const std::filesystem::path& root,int room) {
    const bool title=room==0, garden=room==2, core=room==3;
    const int bars=title?12:24;
    Track s(bars*4*beat,true);
    const int progression[][24]={
        {0,1,2,3, 7,4,3,6, 2,5,3,6},
        {0,1,2,3, 7,3,4,6, 8,5,3,0, 4,7,3,6, 0,1,2,5, 3,7,4,6},
        {3,7,4,0, 3,5,8,6, 4,7,3,0, 8,5,4,6, 3,7,4,0, 3,5,8,6},
        {8,3,0,6, 2,5,3,6, 4,2,3,5, 8,1,0,6, 2,3,4,5, 3,7,4,6}
    };
    // Original eight-bar call/response. Zeros are rests. The return changes register and rhythm.
    const int lead[8][8]={
        {74,0,81,0,78,76,0,0},{0,73,0,76,81,0,0,0},
        {78,0,74,0,71,0,73,74},{0,0,0,0,0,0,0,0},
        {69,0,74,76,0,78,0,0},{0,0,79,0,78,0,74,0},
        {76,0,0,71,0,74,0,0},{73,0,0,0,0,0,0,0}
    };
    const int pattern[3][8]={{1,3,2,4,1,2,3,2},{0,2,4,2,3,1,4,3},{1,2,0,3,1,4,2,3}};
    for(int b=0;b<bars;b++){
        const Chord& c=chords[progression[room][b]];
        const double start=b*4*beat;
        for(int j=0;j<4;j++){
            const double w=tau*hz(c.keys[j]), phase=rnd()*tau;
            for(int side:{-1,1}){
                s.voice(start-.24+j*.026,4*beat+1.12,.071-j*.007,side*.65,[=](double t){
                    double p=w*t*(1+side*.00165)+phase+.11*std::sin(5*t+phase);
                    return smooth(t/.81)*smooth((4*beat+1.12-t)/1.25)*
                        (std::sin(p)+.22*std::sin(2*p)+.064*std::sin(3*p));
                });
            }
        }
        const double w=tau*hz(c.bass);
        s.voice(start,4*beat+.08,title?.07:.157,0,[=](double t){
            const double p=w*t;
            return smooth(t/.065)*smooth((4*beat+.08-t)/.39)*std::exp(-.36*t)*
                (std::sin(p)+.32*std::sin(2*p)+.12*std::sin(3*p));
        });
        for(int j=0;j<8;j++){
            const double onset=start+(j*.5+(j%2?.024:0))*beat;
            int tone=c.keys[pattern[(b/4+room)%3][j]];
            if(!title && (core || (b%8!=7 && (j%2==0 || (b>=8 && b<16))))){
                if(garden){
                    s.chime(onset+.015,tone+12,.064+.025*rnd(),.44*std::cos(j*1.74),.69,.34);
                }else if(core){
                    s.voice(onset,.31,.093,(j%2?.3:-.3),[=](double t){
                        const double p=tau*hz(tone-12)*t;
                        return std::exp(-11*t)*(std::sin(p+1.34*std::exp(-17*t)*std::sin(2*p))+.4*std::sin(2*p));
                    });
                }else{
                    s.chime(onset,tone,.092+.022*rnd(),.43*std::cos(j*2.3),1.72,.24);
                }
            }
            const int melody=lead[b%8][j];
            if(melody && (b<8 || b>=16 || title)){
                if(garden){
                    s.voice(onset,1.32,.108,-.1,[=](double t){
                        const double p=hz(melody)*tau*t+.10*std::sin(31*t);
                        return smooth(t/.12)*smooth((1.32-t)/.82)*(.88+.1*std::sin(24*t))*
                            (std::sin(p)+.18*std::sin(2*p)+.065*std::sin(3*p));
                    });
                }else if(!core || j%2==0){
                    s.chime(onset,melody-(b>=16 ? 12:0),title?.146:.103,(rnd()-.5)*.38,2.56,.27);
                }
            }
            if(b>=8 && b<16 && j==3) s.chime(onset,tone+12,.069,.35,2.2);
            if(title) continue;
            if((j==0 || (core && (j==3 || j==5)) || (room==1 && j==5)) && b%8!=7){
                s.voice(onset,.39,core?.24:.142,0,[](double t){
                    return std::exp(-13*t)*std::sin(tau*(53*t+1.32*(1-std::exp(-43*t))));
                });
            }
            if((j==4 || (core && j==7)) && !garden){
                s.noise(onset,.21,core?.16:.09,.13,.035,.35,7);
                s.chime(onset,55,.054,-.15,.17);
            }
            if((core || b>=8) && j%2 && !garden)
                s.noise(onset,.098,.018+.018*rnd(),j==3?.35:-.34,.36,.89,7);
        }
        if(garden && (b%4==3 || b%4==0))
            s.chime(start+2.76*beat,c.keys[4]+12,.061,.48,1.93);
        if(core && b%4==3)
            s.voice(start+beat*2,2*beat,.06,.33,[=](double t){
                return std::sin(tau*hz(c.keys[1])*2*t)*std::pow(std::sin(t*tau/(4*beat)),2);
            });
    }
    s.space(title?1.96:garden?1.56:1.13);
    const char* names[]={"SW_NightOrbit","SW_ServiceLights","SW_GlassGarden","SW_DynamoPulse"};
    s.write(root,names[room],.128);
}

void effects(const std::filesystem::path& root){
    const char* names[]={"SW_IceBreak","SW_VineBreak","SW_AmberBreak"};
    for(int k=0;k<3;k++){
        Track s(1.15);
        const double pitch[]={1.11,.91,.73};
        s.noise(0,.095,.69,0,.071,.82,8);
        s.noise(.018,.29,.48,.14,.008,.21,6);
        s.voice(.002,.24,.38,0,[=](double t){
            return std::sin(tau*pitch[k]*(133*t+1.8*(1-std::exp(-58*t))))*std::exp(-26*t);
        });
        for(int i=0;i<32;i++){
            const double t=.009+std::pow(rnd(),2)*.51, pan=rnd()*1.68-.84;
            const double f=(890+3120*rnd())*pitch[k], amp=(.04+.083*rnd())*std::exp(-3*t);
            s.noise(t,.074,amp*1.53,pan,.19,.96,9);
            s.voice(t,.47,amp,pan,[=](double a){
                const double p=tau*f*a;
                return (std::sin(p)+.36*std::sin(1.47*p)+.17*std::sin(2.34*p))*std::exp(-(16+f*.004)*a);
            });
        }
        s.chime(.012,86-k*3,.14,-.18,.93,.27);
        s.space(.95);
        s.write(root,names[k],.093,.86);
    }

    Track spark(.82);
    spark.voice(0,.18,.19,0,[](double t){
        return std::sin(tau*(410*t+2140*t*t))*std::sin(t/.18*tau*.5);
    });
    spark.chime(.018,81,.17,-.12,.54);
    spark.chime(.102,86,.21,.14,.67);
    spark.chime(.153,90,.055,.32,.47);
    spark.space(1.15);
    spark.write(root,"SW_StarlightReturn",.115);

    Track upgrade(1.32);
    upgrade.noise(.003,.082,.35,.03,.06,.52,7);
    upgrade.chime(0,50,.35,0,.49,.46);
    int chord[]={62,69,74,78,81};
    for(int i=0;i<5;i++) upgrade.chime(.062*i,chord[i],.22-i*.017,(i-2)*.19,.8+.06*i,.23);
    upgrade.chime(.257,86,.064,-.19,1);
    upgrade.space(1.23);
    upgrade.write(root,"SW_ResearchComplete",.128);

    Track nova(2.78);
    nova.noise(.014,1.26,.53,0,.005,.18,5);
    nova.voice(0,1.85,.51,0,[](double t){
        const double p=tau*(48*t+5.1*(1-std::exp(-19*t)));
        return (std::sin(p)+.35*std::sin(2*p))*std::exp(-2.94*t);
    });
    for(int i=0;i<5;i++) nova.chime(.09+.089*i,chord[i],.161,(i-2)*.24,2.25,.36);
    for(int i=0;i<35;i++) nova.chime(.014+.93*rnd(),86+int(18*rnd()),.042,.92*(2*rnd()-1),.53,.44);
    nova.space(1.74);
    nova.write(root,"SW_CoreBloom",.139,.88);
}
}

int main(int argc,char** argv) {
    if(argc!=2) return 1;
    const std::filesystem::path root(argv[1]);
    std::filesystem::create_directories(root);
    for(int i=0;i<4;i++) score(root,i);
    effects(root);
}
