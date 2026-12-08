#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "mp_sdk_audio.h"
#include "Convolver.h"
#include "CabinetIR.h"
using namespace gmpi;
class ShortCabinetMonoSEM final : public MpBase2 {
    AudioInPin inL;
    AudioOutPin outL;
    cabinet::Convolver left;
    double preparedRate=0;
    void prepare(double rate) noexcept {
        try {
        if(!std::isfinite(rate)||rate<8000||rate>768000) { preparedRate=0; return; }
        if(rate!=preparedRate) {
            left.prepare(cabinet::resample(cabinet::mono,rate,cabinet::sourceRate),rate);
            preparedRate=rate;
        }
        left.reset();
        } catch (...) { preparedRate=0; }
    }
public:
    ShortCabinetMonoSEM() {
        initializePin(inL);
        initializePin(outL);
        setSubProcess(&ShortCabinetMonoSEM::subProcess);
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
        setSleep(false);
        setSubProcess(&ShortCabinetMonoSEM::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        for(int i=0;i<n;++i){
            ol[i]=preparedRate>0?left.process(il[i]):il[i];
        }
    }
};
namespace { auto registration=Register<ShortCabinetMonoSEM>::withId(L"Pandocrator ShortCabinetMonoSEM"); }
