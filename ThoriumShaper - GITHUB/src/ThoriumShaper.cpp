#include <cstdio>
#include <cmath>
#include <algorithm>
#include "mpc_plugin.h"
#include "DuckBus.h"

namespace {
enum P {
    kAct = 0, kShp, kDep, kRelM, kRelS, kAtt, kHld, kMix, kOut,
    kIn1, kVel1, kAcc1, kMTr1,
    kIn2, kVel2, kAcc2, kMTr2,
    kMIn, kMDk, kMOu, kN
};
enum S { kSt = 0, kAt, kHd, kRl };
}

class ThoriumShaper : public mpc::Plugin {
public:
    ThoriumShaper() : mpc::Plugin(makeInfo()) {
        addParam(mpc::boolParam("active", "Active", true));
        addParam(mpc::choiceParam("shape", "Shape", {"Tight Sub", "Classic Pump", "S-Curve", "Punch Dip", "Gate Block", "Linear"}, 3));
        addParam(mpc::floatParam("depth", "Depth", 0, 100, 100, "%", 0));
        addParam(mpc::logParam("relms", "Release", 10, 1000, 120, "ms", 0));
        addParam(mpc::floatParam("relslope", "Rel Slope", -100, 100, -20, "%", 0));
        addParam(mpc::logParam("attack", "Attack", 0.5f, 100, 0.5f, "ms", 1));
        addParam(mpc::floatParam("hold", "Hold", 0, 300, 10, "ms", 0));
        addParam(mpc::floatParam("mix", "Mix", 0, 100, 100, "%", 0));
        addParam(mpc::floatParam("outgain", "Gain", -12, 12, 0, "dB", 1));

        addParam(mpc::choiceParam("in1", "Input 1", {"Off", "Bus 1", "Bus 2", "Bus 3", "Bus 4", "Bus 5", "Bus 6", "Bus 7", "Bus 8"}, 1));
        addParam(mpc::floatParam("velsens1", "Vel Sens 1", 0, 100, 0, "%", 0));
        addParam(mpc::floatParam("trigacum1", "Trig Acum 1", 0, 100, 100, "%", 0));
        addParam(mpc::floatParam("trigmeter1", "Midi Trig 1", 0, 100, 0, "%", 0));

        addParam(mpc::choiceParam("in2", "Input 2", {"Off", "Bus 1", "Bus 2", "Bus 3", "Bus 4", "Bus 5", "Bus 6", "Bus 7", "Bus 8"}, 0));
        addParam(mpc::floatParam("velsens2", "Vel Sens 2", 0, 100, 0, "%", 0));
        addParam(mpc::floatParam("trigacum2", "Trig Acum 2", 0, 100, 100, "%", 0));
        addParam(mpc::floatParam("trigmeter2", "Midi Trig 2", 0, 100, 0, "%", 0));

        addParam(mpc::floatParam("inmeter", "Input", 0, 100, 0, "dB", 0));
        addParam(mpc::floatParam("duckmeter", "Reduction", 0, 100, 0, "dB", 0));
        addParam(mpc::floatParam("outmeter", "Output", 0, 100, 0, "dB", 0));

        addProgram("01 Kick Punch Priority",        {1, 3, 100, 120, -20, 0.5f, 10, 100, 0, 1,  0, 100, 0, 0,  0, 100, 0, 0, 0, 0});
        addProgram("02 Kick Sub Preserver",         {1, 0,  65, 140, -80, 1.0f, 20, 100, 0, 1,  0,  25, 0, 0,  0,  25, 0, 0, 0, 0});
        addProgram("03 Kick & Bass Separator",      {1, 4,  95,  80, -10, 0.5f, 40, 100, 0, 1,  0,  10, 0, 0,  0,  10, 0, 0, 0, 0});
        addProgram("04 Kick Crunch/Tail Shaper",    {1, 3,  80, 180,  15, 0.5f, 15, 100, 0, 1,  0,  60, 0, 0,  0,  60, 0, 0, 0, 0});
        addProgram("05 Punch Priority Lead",        {1, 3,  60, 180,  20, 1.0f, 15, 100, 0, 1,  0,  40, 0, 0,  0,  40, 0, 0, 0, 0});
        addProgram("06 Punch Priority Pads/Chords", {1, 2,  75, 250,  45, 1.5f, 25, 100, 0, 1,  0,  20, 0, 0,  0,  20, 0, 0, 0, 0});
        addProgram("07 Punch Priority Drums/Perc",  {1, 3,  55, 120,   0, 0.5f, 10, 100, 0, 1, 20,  60, 0, 0, 20,  60, 0, 0, 0, 0});
    }

    void prepare(double s, int m) override {
        sr_ = s > 1000 ? s : 44100;
        (void)m;
        reset();
    }

    void reset() override {
        st_ = kSt;
        ph_ = 0;
        cv_ = sv_ = ad_ = 0;
        t1_ = t2_ = 0;
        ip_ = op_ = tp1_ = tp2_ = dp_ = 0;
        for (int k = kShp; k <= kAcc2; ++k) notifyHostParameterChanged(k);
        requestDisplayUpdate();
    }
    void process(mpc::ProcessContext& ctx) override {
        const int nf = ctx.numFrames;
        if (nf <= 0) return;

        const bool act = getBool(kAct);
        const int shp = getInt(kShp);
        const float dep = get(kDep) * 0.01f;
        const float rlm = get(kRelM);
        const float slp = get(kRelS) * 0.01f;
        const float att = get(kAtt);
        const float hld = get(kHld);
        const float mix = get(kMix) * 0.01f;
        const float outg = std::pow(10.0f, get(kOut) * 0.05f);

        const int i1 = getInt(kIn1) - 1;
        const float vs1 = get(kVel1) * 0.01f;
        const float ac1 = get(kAcc1) * 0.01f;

        const int i2 = getInt(kIn2) - 1;
        const float vs2 = get(kVel2) * 0.01f;
        const float ac2 = get(kAcc2) * 0.01f;

        float tv1 = 0.0f;
        float tv2 = 0.0f;
        auto* sh = duckbus::getSharedState();

        if (i1 >= 0) {
            uint32_t c = sh->buses[i1].counter.load(std::memory_order_acquire);
            if (c != t1_) {
                t1_ = c;
                tv1 = sh->buses[i1].velocity.load(std::memory_order_relaxed);
            }
        }
        if (i2 >= 0) {
            uint32_t c = sh->buses[i2].counter.load(std::memory_order_acquire);
            if (c != t2_) {
                t2_ = c;
                tv2 = sh->buses[i2].velocity.load(std::memory_order_relaxed);
            }
        }
        for (int i = 0; i < ctx.numMidiEvents; ++i) {
            if (ctx.midi[i].isNoteOn() && ctx.midi[i].velocity() > 0) {
                tv1 = std::max(tv1, ctx.midi[i].velocity() / 127.0f);
            }
        }

        if (tv1 > 0.0f) {
            st_ = kAt;
            ph_ = 0;
            sv_ = cv_ * ac1;
            float baseDuck = dep * ((1.0f - vs1) + vs1 * tv1);
            ad_ = (ac1 < 0.01f) ? baseDuck : mpc::clamp(sv_ + baseDuck * (1.0f - 0.5f * ac1), baseDuck, 1.0f);
            tp1_ = tv1 * 100.0f;
        } else if (tv2 > 0.0f) {
            st_ = kAt;
            ph_ = 0;
            sv_ = cv_ * ac2;
            float baseDuck = dep * ((1.0f - vs2) + vs2 * tv2);
            ad_ = (ac2 < 0.01f) ? baseDuck : mpc::clamp(sv_ + baseDuck * (1.0f - 0.5f * ac2), baseDuck, 1.0f);
            tp2_ = tv2 * 100.0f;
        }

        double hm = hld;
        double rm = rlm;
        if (shp == 3) {
            hm *= 0.3;
            rm *= 0.45;
        } else if (shp == 4) {
            hm *= 1.8;
        }

        const double as = std::max(1.0, att * 0.001 * sr_);
        const double hs = hm * 0.001 * sr_;
        const double rs = std::max(1.0, rm * 0.001 * sr_);

        float bi = 0, bo = 0, bd = 0;
        const float* in0 = ctx.numInputs > 0 ? ctx.inputs[0] : nullptr;
        const float* in1 = ctx.numInputs > 1 ? ctx.inputs[1] : in0;
        float* ou0 = ctx.numOutputs > 0 ? ctx.outputs[0] : nullptr;
        float* ou1 = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;

        for (int f = 0; f < nf; ++f) {
            if (st_ == kAt) {
                ph_ += 1.0;
                float t = mpc::clamp((float)(ph_ / as), 0.0f, 1.0f);
                cv_ = sv_ + (ad_ - sv_) * t;
                if (t >= 1.0f) {
                    ph_ = 0;
                    st_ = hs > 0 ? kHd : kRl;
                }
            } else if (st_ == kHd) {
                ph_ += 1.0;
                cv_ = ad_;
                if (ph_ >= hs) {
                    ph_ = 0;
                    st_ = kRl;
                }
            } else if (st_ == kRl) {
                ph_ += 1.0;
                float t = mpc::clamp((float)(ph_ / rs), 0.0f, 1.0f);
                float c = curve(t, shp, slp);
                cv_ = ad_ * (1.0f - c);
                if (t >= 1.0f) {
                    cv_ = 0;
                    st_ = kSt;
                }
            }

            float x0 = in0 ? in0[f] : 0;
            float x1 = in1 ? in1[f] : 0;
            bi = std::max(bi, std::max(std::abs(x0), std::abs(x1)));

            float eff = act ? (mix * cv_) : 0.0f;
            bd = std::max(bd, eff);
            float g = 1.0f - eff;

            float y0 = x0 * g * outg;
            float y1 = x1 * g * outg;
            bo = std::max(bo, std::max(std::abs(y0), std::abs(y1)));

            if (ou0) ou0[f] = y0;
            if (ou1) ou1[f] = y1;
        }

        ip_ = std::max(bi, ip_ * 0.92f);
        op_ = std::max(bo, op_ * 0.92f);
        dp_ = std::max(bd * 100.0f, dp_ * 0.92f);

        set(kMIn, mpc::clamp(ip_ * 100, 0.0f, 100.0f));
        set(kMTr1, mpc::clamp(tp1_, 0.0f, 100.0f));
        set(kMTr2, mpc::clamp(tp2_, 0.0f, 100.0f));
        set(kMDk, mpc::clamp(dp_, 0.0f, 100.0f));
        set(kMOu, mpc::clamp(op_ * 100, 0.0f, 100.0f));

        notifyHostParameterChanged(kMIn);
        notifyHostParameterChanged(kMTr1);
        notifyHostParameterChanged(kMTr2);
        notifyHostParameterChanged(kMDk);
        notifyHostParameterChanged(kMOu);

        tp1_ *= 0.88f;
        tp2_ *= 0.88f;
    }

    bool formatValue(int i, float v, std::string& o) override {
        char b[32];
        if (i == kDep || i == kMix || i == kVel1 || i == kAcc1 || i == kMTr1 || i == kVel2 || i == kAcc2 || i == kMTr2) {
            snprintf(b, 32, "%.0f%%", v);
            o = b;
            return true;
        }
        if (i == kRelS) {
            snprintf(b, 32, "%+.0f%%", v);
            o = b;
            return true;
        }
        if (i == kOut) {
            snprintf(b, 32, "%+.1f dB", v);
            o = b;
            return true;
        }
        if (i == kAtt) {
            snprintf(b, 32, "%.1f ms", v);
            o = b;
            return true;
        }
        if (i == kHld || i == kRelM) {
            snprintf(b, 32, "%.0f ms", v);
            o = b;
            return true;
        }
        if (i == kMIn || i == kMOu) {
            float db = (v < 0.05f) ? -60.0f : 20.0f * std::log10(v * 0.01f);
            snprintf(b, 32, "%.1f dB", db);
            o = b;
            return true;
        }
        if (i == kMDk) {
            float g = 1.0f - (v * 0.01f);
            float db = (g <= 0.001f) ? -60.0f : 20.0f * std::log10(g);
            snprintf(b, 32, "%.1f dB", db);
            o = b;
            return true;
        }
        return false;
    }

    void parameterChanged(int i, float v) override {
        (void)i;
        (void)v;
    }

private:
    static float curve(float t, int s, float sl) {
        float c = t;
        if (s == 0) c = 1.0f - std::pow(1.0f - t, 3.0f);
        else if (s == 1) c = std::pow(t, 2.4f);
        else if (s == 2) c = t * t * (3.0f - 2.0f * t);
        else if (s == 3) c = 1.0f - std::pow(1.0f - t, 4.0f);
        else if (s == 4) c = t < 0.75f ? 0.0f : std::pow((t - 0.75f) / 0.25f, 1.5f);
        if (sl > 0.001f) c = std::pow(c, 1.0f + sl * 2.5f);
        else if (sl < -0.001f) c = 1.0f - std::pow(1.0f - c, 1.0f + (-sl) * 2.5f);
        return mpc::clamp(c, 0.0f, 1.0f);
    }

    static mpc::PluginInfo makeInfo() {
        mpc::PluginInfo i;
        i.name = "ThoriumShaper";
        i.vendor = "Meltdown";
        i.uniqueId = MPC_FOURCC('M', 'D', 'S', 'H');
        i.version = 1100;
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.tailSamples = 0;
        return i;
    }

    double sr_ = 44100, ph_ = 0;
    int st_ = kSt;
    float cv_ = 0, sv_ = 0, ad_ = 0, ip_ = 0, op_ = 0, tp1_ = 0, tp2_ = 0, dp_ = 0;
    uint32_t t1_ = 0, t2_ = 0;
};

MPC_PLUGIN_ENTRY(ThoriumShaper)
