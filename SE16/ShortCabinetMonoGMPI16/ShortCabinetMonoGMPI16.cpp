#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Processor.h"
#include "Convolver.h"
#include "CabinetIR.h"
using namespace gmpi;
class ShortCabinetMonoGMPI16 final : public Processor {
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
    ShortCabinetMonoGMPI16() {
        setSubProcess(&ShortCabinetMonoGMPI16::subProcess);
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
        setSleep(false);
        setSubProcess(&ShortCabinetMonoGMPI16::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        for(int i=0;i<n;++i){
            ol[i]=preparedRate>0?left.process(il[i]):il[i];
        }
    }
};
namespace { auto registration=Register<ShortCabinetMonoGMPI16>::withXml(R"XML(<Plugin id="Pandocrator ShortCabinetMonoGMPI16" name="Short Cabinet Convolver Mono [GMPI16]" category="Pandocrator DSP"><Audio>
<Pin id="0" name="Audio In" direction="in" datatype="float" rate="audio" />
<Pin id="1" name="Audio Out" direction="out" datatype="float" rate="audio" />
</Audio></Plugin>)XML"); }
