#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "mp_sdk_audio.h"
#include "Convolver.h"
#include "CabinetIR.h"
using namespace gmpi;
class ShortCabinetStereoSEM final : public MpBase2 {
    AudioInPin inL;
    AudioOutPin outL;
    AudioInPin inR;
    AudioOutPin outR;
    cabinet::Convolver left,right;
    double preparedRate=0;
    void prepare(double rate) noexcept {
        try {
        if(!std::isfinite(rate)||rate<8000||rate>768000) { preparedRate=0; return; }
        if(rate!=preparedRate) {
            left.prepare(cabinet::resample(cabinet::left,rate,cabinet::sourceRate),rate);
            right.prepare(cabinet::resample(cabinet::right,rate,cabinet::sourceRate),rate);
            preparedRate=rate;
        }
        left.reset();right.reset();
        } catch (...) { preparedRate=0; }
    }
public:
    ShortCabinetStereoSEM() {
        initializePin(inL);
        initializePin(outL);
        initializePin(inR);
        initializePin(outR);
        setSubProcess(&ShortCabinetStereoSEM::subProcess);
    }
    int32_t MP_STDCALL open() override {
        const auto result=MpBase2::open();
        if(result!=gmpi::MP_OK)return result;
        prepare(getSampleRate());
        host.SetLatency(0);
        return result;
    }
    void onGraphStart() override {
        MpBase2::onGraphStart();
        prepare(getSampleRate());
        onSetPins();
    }
    void onSetPins() override {
        outL.setStreaming(true);
        outR.setStreaming(true);
        setSleep(false);
        setSubProcess(&ShortCabinetStereoSEM::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        auto* ir=getBuffer(inR); auto* orr=getBuffer(outR);
        for(int i=0;i<n;++i){
            const float l=il[i],r=ir[i]; ol[i]=preparedRate>0?left.process(l):l; orr[i]=preparedRate>0?right.process(r):r;
        }
    }
};
namespace { auto registration=Register<ShortCabinetStereoSEM>::withId(L"Pandocrator ShortCabinetStereoSEM"); }
