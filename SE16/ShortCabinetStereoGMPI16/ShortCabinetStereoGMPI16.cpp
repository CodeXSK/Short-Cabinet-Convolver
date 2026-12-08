#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Processor.h"
#include "Convolver.h"
#include "CabinetIR.h"
using namespace gmpi;
class ShortCabinetStereoGMPI16 final : public Processor {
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
    ShortCabinetStereoGMPI16() {
        setSubProcess(&ShortCabinetStereoGMPI16::subProcess);
    }
    ReturnCode open(api::IUnknown* phost) override {
        const auto result=Processor::open(phost);
        if(result!=ReturnCode::Ok)return result;
        prepare(host->getSampleRate());
        host->setLatency(0);
        return result;
    }
    void onGraphStart() override {
        Processor::onGraphStart();
        prepare(host->getSampleRate());
        onSetPins();
    }
    void onSetPins() override {
        outL.setStreaming(true);
        outR.setStreaming(true);
        setSleep(false);
        setSubProcess(&ShortCabinetStereoGMPI16::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        auto* ir=getBuffer(inR); auto* orr=getBuffer(outR);
        for(int i=0;i<n;++i){
            const float l=il[i],r=ir[i]; ol[i]=preparedRate>0?left.process(l):l; orr[i]=preparedRate>0?right.process(r):r;
        }
    }
};
namespace { auto registration=Register<ShortCabinetStereoGMPI16>::withXml(R"XML(<Plugin id="Pandocrator ShortCabinetStereoGMPI16" name="Short Cabinet Convolver Stereo [GMPI16]" category="Pandocrator DSP"><Audio>
<Pin id="0" name="Audio In L" direction="in" datatype="float" rate="audio" />
<Pin id="1" name="Audio Out L" direction="out" datatype="float" rate="audio" />
<Pin id="2" name="Audio In R" direction="in" datatype="float" rate="audio" />
<Pin id="3" name="Audio Out R" direction="out" datatype="float" rate="audio" />
</Audio></Plugin>)XML"); }
