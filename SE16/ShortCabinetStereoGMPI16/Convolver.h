#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>
#include <cstddef>
#include <array>
namespace cabinet {
constexpr double pi=3.1415926535897932384626433832795;
// Bandlimited, zero-extended resampling; impulse area scaling preserves gain.
template<size_t N> std::vector<float> resample(const std::array<float,N>& src,double rate,double sourceRate=44100.0) {
 if (!std::isfinite(rate)||rate<8000||rate>768000) rate=sourceRate;
 if(rate==sourceRate) return {src.begin(),src.end()};
 const double ratio=rate/sourceRate, cutoff=std::min(1.0,ratio), radius=48.0/cutoff;
 std::vector<float> dst(static_cast<size_t>(std::ceil(N*ratio)));
 for(size_t n=0;n<dst.size();++n){
  const double t=n/ratio;
  const int lo=std::max(0,int(std::ceil(t-radius))), hi=std::min(int(N)-1,int(std::floor(t+radius)));
  double sum=0;
  for(int j=lo;j<=hi;++j){const double d=t-j, a=pi*d*cutoff; const double sinc=std::abs(a)<1e-12?1:std::sin(a)/a;
   const double w=0.42+0.5*std::cos(pi*d/radius)+0.08*std::cos(2*pi*d/radius);
   sum+=src[j]*sinc*w*cutoff;
  } dst[n]=float(sum/ratio);
 }
 return dst;
}
class Partition {
 using C=std::complex<float>;
 size_t B=0,F=0,K=0,pos=0,slot=0;
 std::vector<float> input,tail,overlap;
 std::vector<C> h,x,tmp,acc,roots;
 std::vector<size_t> rev;
 void fft(std::vector<C>& a,bool inverse) noexcept {
  for(size_t i=0;i<F;++i)if(i<rev[i])std::swap(a[i],a[rev[i]]);
  for(size_t len=2;len<=F;len*=2){size_t half=len/2, step=F/len;
   for(size_t i=0;i<F;i+=len)for(size_t j=0;j<half;++j){C w=roots[j*step];if(inverse)w=std::conj(w);C u=a[i+j],v=a[i+j+half]*w;a[i+j]=u+v;a[i+j+half]=u-v;}}
  if(inverse){float scale=1.f/float(F);for(auto& v:a)v*=scale;}
 }
 void finishBlock() noexcept {
  for(size_t i=0;i<B;++i)tmp[i]=C(input[i],0);
  std::fill(tmp.begin()+B,tmp.end(),C{});fft(tmp,false);
  const size_t bins=B+1;
  std::copy_n(tmp.begin(),bins,x.begin()+slot*bins);
  std::fill(acc.begin(),acc.end(),C{});
  size_t idx=slot;
  for(size_t k=0;k<K;++k){const C* a=x.data()+idx*bins;const C* b=h.data()+k*bins;
   for(size_t j=0;j<bins;++j)acc[j]+=a[j]*b[j];
   idx=idx?idx-1:K-1;
  }
  acc[0]=C(acc[0].real(),0);acc[B]=C(acc[B].real(),0);
  for(size_t j=1;j<B;++j)acc[F-j]=std::conj(acc[j]);
  fft(acc,true);
  for(size_t i=0;i<B;++i){tail[i]=acc[i].real()+overlap[i];overlap[i]=acc[B+i].real();}
  if(++slot==K)slot=0;
 }
public:
 void prepare(const std::vector<float>& ir,size_t block,size_t parts){
  B=block;F=2*B;K=parts;const size_t bins=B+1;
  input.assign(B,0);tail.assign(B,0);overlap.assign(B,0);
  h.assign(K*bins,C{});x.assign(K*bins,C{});tmp.assign(F,C{});acc.assign(F,C{});roots.resize(B);rev.resize(F);
  for(size_t i=0;i<B;++i){double a=-2*pi*i/F;roots[i]=C(float(std::cos(a)),float(std::sin(a)));}
  for(size_t i=0;i<F;++i){size_t a=i,b=0;for(size_t n=F;n>1;n>>=1){b=(b<<1)|(a&1);a>>=1;}rev[i]=b;}
  for(size_t k=0;k<K;++k){std::fill(tmp.begin(),tmp.end(),C{});for(size_t j=0;j<B;++j){size_t i=(k+1)*B+j;if(i<ir.size())tmp[j]=C(ir[i],0);}fft(tmp,false);std::copy_n(tmp.begin(),bins,h.begin()+k*bins);}
  reset();
 }
 void reset() noexcept {pos=slot=0;std::fill(x.begin(),x.end(),C{});std::fill(input.begin(),input.end(),0);std::fill(tail.begin(),tail.end(),0);std::fill(overlap.begin(),overlap.end(),0);}
 float process(float v) noexcept {float y=tail[pos];input[pos]=v;if(++pos==B){finishBlock();pos=0;}return y;}
};
// A single uniform frequency-domain delay line avoids the repeated FFT overhead
// of non-uniform banks for this approximately 94 ms cabinet IR.
class Convolver {
 size_t B=0,write=0;
 std::vector<float> head,history;
 Partition tail;
 bool hasTail=false;
public:
 void prepare(const std::vector<float>& ir,double /*rate*/){
  const size_t preferred=ir.size()<=2048?128:ir.size()<=12000?256:ir.size()<=48000?512:1024;
  B=std::max(size_t(4),std::min(preferred,(ir.size()+3)/4*4));
  head.assign(B,0);std::copy_n(ir.begin(),std::min(B,ir.size()),head.begin());
  history.assign(2*B,0);write=0;
  hasTail=ir.size()>B;
  if(hasTail)tail.prepare(ir,B,(ir.size()-B+B-1)/B);
 }
 void reset() noexcept {write=0;std::fill(history.begin(),history.end(),0);if(hasTail)tail.reset();}
 float process(float v) noexcept {
  if(head.empty())return 0;
  if(!std::isfinite(v)||std::abs(v)<1e-20f)v=0;
  v=std::max(-1e6f,std::min(1e6f,v));
  write=write?write-1:B-1;history[write]=history[write+B]=v;
  const float* p=history.data()+write;
  float a=0,b=0,c=0,d=0;
  for(size_t i=0;i<B;i+=4){a+=p[i]*head[i];b+=p[i+1]*head[i+1];c+=p[i+2]*head[i+2];d+=p[i+3]*head[i+3];}
  float y=(a+b)+(c+d);if(hasTail)y+=tail.process(v);
  return !std::isfinite(y)||std::abs(y)<1e-20f?0:y;
 }
};
}
