#include "Shared/Convolver.h"
#include "Shared/CabinetIR.h"
#include <iostream>
#include <random>
#include <chrono>
#include <limits>
#include <iomanip>
static double impulse(const std::vector<float>& h,double rate){
 cabinet::Convolver c;c.prepare(h,rate);double e=0;
 for(size_t i=0;i<h.size()+2048;++i){float y=c.process(i==0?1:0);e=std::max(e,std::abs(double(y)-(i<h.size()?h[i]:0)));}
 c.reset();if(!std::isfinite(c.process(std::numeric_limits<float>::quiet_NaN())))return 1e9;
 return e;
}
static double randomTest(const std::vector<float>& h,double rate,size_t samples){
 cabinet::Convolver c;c.prepare(h,rate);std::mt19937 gen(1);std::uniform_real_distribution<float> dist(-1,1);std::vector<float>x(samples);for(auto& a:x)a=dist(gen);
 double err=0;for(size_t i=0;i<x.size();++i){float y=c.process(x[i]);double ref=0;for(size_t j=0;j<std::min(i+1,h.size());++j)ref+=double(x[i-j])*h[j];if(!std::isfinite(y))return 1e9;err=std::max(err,std::abs(y-ref));}return err;
}
static double mag(const std::vector<float>& h,double rate,double f){std::complex<double> a{};for(size_t i=0;i<h.size();++i)a+=double(h[i])*std::polar(1.0,-2*cabinet::pi*f*i/rate);return std::abs(a);}
int main(){
 std::cout<<std::setprecision(8);const auto original=cabinet::resample(cabinet::left,cabinet::sourceRate,cabinet::sourceRate);
 for(size_t n:{1,3,7,127,128,129,255,256,257,511,512,513,2048,2049,12000,12001}){
  std::mt19937 gen(7);std::uniform_real_distribution<float> dist(-0.02f,0.02f);std::vector<float> h(n);for(auto& v:h)v=dist(gen);
  if(impulse(h,44100)>2e-6||randomTest(h,44100,2048)>2e-5){std::cerr<<"Boundary failure at "<<n<<" taps\n";return 1;}
 }
 std::cout<<"16 boundary-length cases passed\n";
 for(double rate:{8000.,32000.,44100.,48000.,88200.,96000.,176400.,192000.,384000.,768000.}){
  const auto l=cabinet::resample(cabinet::left,rate,cabinet::sourceRate),r=cabinet::resample(cabinet::right,rate,cabinet::sourceRate),m=cabinet::resample(cabinet::mono,rate,cabinet::sourceRate);
  double e=std::max({impulse(l,rate),impulse(r,rate),impulse(m,rate)});
  double err=std::max(randomTest(l,rate,rate<=192000?20000:4096),randomTest(r,rate,4096));
  if(e>2e-6||err>2e-5){std::cerr<<"DSP error at "<<rate<<" Hz\n";return 2;}
  double db=0;for(double f:{100.,200.,500.,1000.,3000.,5000.,10000.}){if(f>=std::min(rate,double(cabinet::sourceRate))*0.4)continue;double a=mag(original,cabinet::sourceRate,f),b=mag(l,rate,f);if(a>0.01&&b>1e-12)db=std::max(db,std::abs(20*std::log10(b/a)));}
  std::cout<<rate<<" Hz, "<<l.size()<<" taps; impulse max error (L/R/M) "<<e<<"; random max error "<<err<<"; selected passband magnitude max difference "<<db<<" dB\n";
 }
}
