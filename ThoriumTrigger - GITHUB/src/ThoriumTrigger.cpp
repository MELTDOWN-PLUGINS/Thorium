#include "mpc_plugin.h"
#include "DuckBus.h"

namespace {
enum P { kAct = 0, kBus, kTrig, kN };
}

class ThoriumTrigger : public mpc::Plugin {
public:
    ThoriumTrigger() : mpc::Plugin(makeInfo()) {
        addParam(mpc::boolParam("active", "Active", true));
        addParam(mpc::choiceParam("bus", "Trigger Bus", {"Bus 1", "Bus 2", "Bus 3", "Bus 4", "Bus 5", "Bus 6", "Bus 7", "Bus 8"}, 0));
        addParam(mpc::floatParam("trig", "Midi Trigger", 0, 100, 0, "%", 0));

        addProgram("Kick Bus 1", {1, 0, 0});
        addProgram("Kick Bus 2", {1, 1, 0});
    }

    void prepare(double s, int m) override {
        (void)s;
        (void)m;
    }

    void reset() override {
        mv_ = lm_ = 0;
    }

    void process(mpc::ProcessContext& ctx) override {
        const bool act = getBool(kAct);
        const int b = getInt(kBus);

        for (int i = 0; i < ctx.numMidiEvents; ++i) {
            const auto& e = ctx.midi[i];
            if (act && e.isNoteOn() && e.velocity() > 0) {
                float v = mpc::clamp(e.velocity() / 127.0f, 0.0f, 1.0f);
                duckbus::sendTrigger(b, v);
                mv_ = v * 100.0f;
            }
        }

        if (mv_ > 0.5f || lm_ > 0.5f) {
            set(kTrig, mv_);
            notifyHostParameterChanged(kTrig);
            lm_ = mv_;
        }
        mv_ *= 0.85f;

        for (int c = 0; c < ctx.numOutputs; ++c) {
            if (ctx.outputs[c]) {
                for (int f = 0; f < ctx.numFrames; ++f) {
                    ctx.outputs[c][f] = 0.0f;
                }
            }
        }
    }

    void parameterChanged(int i, float v) override {
        (void)i;
        (void)v;
    }

private:
    static mpc::PluginInfo makeInfo() {
        mpc::PluginInfo i;
        i.name = "ThoriumTrigger";
        i.vendor = "Meltdown";
        i.uniqueId = MPC_FOURCC('M', 'D', 'S', 'N');
        i.version = 1100;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 1;
        return i;
    }

    float mv_ = 0, lm_ = 0;
};

MPC_PLUGIN_ENTRY(ThoriumTrigger)
