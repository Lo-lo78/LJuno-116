#pragma once
#include <algorithm>
#include <cmath>
namespace biscot {
// Original JSFX-derived voicing; 6581 retains its nonlinear signal path.
// 8580 cutoff is calibrated to the bundled reSIDfp Default BP centres.
// Warm adds a separate TPT two-integrator filter, sharing the portable state.
struct SidFilterCore {
    double lp = 0, bp = 0, hp = 0, body = 0;
    static double softclip(double x) noexcept { return x/(1.+std::abs(x)); }
    static double clamp(double x,double lo,double hi) noexcept {return std::max(lo,std::min(hi,x));}
    void reset() noexcept {lp=bp=hp=body=0;}
    static constexpr double pi=3.1415926535897932384626433832795;
    static double cutoff8580(double reg) noexcept {return 7.*std::max(.5,clamp(reg,0.,2047.));}
    // Darker 6581 calibration: BP centres measured from bundled reSIDfp
    // Dark (curve .75), PAL 985248 Hz, 96 kHz, resonance 15, one voice.
    // The analog chips vary, so this is a darker reference, not an exact R4 identity.
    // Keep a finite low cutoff, the native integrators and all Dirtier voicing.
    static double cutoff6581(double reg) noexcept {
        constexpr double hz[]={222.232,222.232,222.232,222.232,823.862,1391.47,2679.16,4524.99,5880.67,7642.52,9932.22,11322.7,12907.9,14715.1,14715.1,16775.1,16775.1};
        const double x=clamp(reg,0.,2047.);
        const unsigned i=std::min(15u,unsigned(x/128.));
        return hz[i]+(hz[i+1]-hz[i])*(x-i*128.)/(i==15?127.:128.);
    }
    // Two integrators, pure LP/BP/HP taps, no parallel BP leak into LP.
    // BP polarity follows the native Biscot integrators. A gentle pre-filter
    // low shelf and post-filter soft saturation preserve the synth character.
    double processWarm8580(double input,double reg,double resonance,double sr,
                          bool onLP,bool onBP,bool onHP,double lg,double bg,double hg,double ro) noexcept {
        sr=std::max(1.,sr);
        const double res=clamp(resonance+15.*ro,0.,15.)/15.;
        const double q=.72*std::pow(2.56/.72,res);
        const double k=(1.-.60*clamp(ro,0.,1.))/q;
        const double g=std::tan(pi*std::min(cutoff8580(reg),sr*.42)/sr);
        body+=(1.-std::exp(-2.*pi*135./sr))*(input-body);
        const double x=input+.12*body;
        // Trapezoidal integrator equivalent states (bp, lp). Keep their
        // representation in the existing snapshot fields; traces tag the engine.
        const double v1=(bp+g*(x-lp))/(1.+g*(g+k));
        const double v2=lp+g*v1;
        bp=2.*v1-bp;lp=2.*v2-lp;hp=x-k*v1-v2;
        if(!onLP&&!onBP&&!onHP)return input;
        const double out=((onLP?v2*lg:0.)+(onBP?v1*bg:0.)+(onHP?hp*hg:0.))*(1.06+.20*res);
        // Smooth odd saturation, unity small-signal gain; no DC injection.
        const double z=.35*out;
        return .82*out+.18*out/std::sqrt(1.+z*z);
    }
    double process(double input, double reg, double resonance, double sampleRate,
                   bool model6581, bool onLP,bool onBP,bool onHP,
                   double lpGain=1.,double bpGain=1.,double hpGain=1.,double resonanceOffset=0.,bool warm8580=false) noexcept {
        if(warm8580&&!model6581)return processWarm8580(input,reg,resonance,sampleRate,onLP,onBP,onHP,lpGain,bpGain,hpGain,resonanceOffset);
        const double sr=std::max(1.,sampleRate);
        const double cutNorm=clamp(reg,0.,2047.)/2047.;
        const double resNorm=clamp(resonance+15.*resonanceOffset,0.,15.)/15.;
        const double cutoff=std::min((model6581?cutoff6581(reg)
                                                  :cutoff8580(reg)),sr*0.42);
        // Fixed per sample rate, not per cutoff: avoid coefficient jumps during sweeps.
        // The original Euler integrators need substeps to reach ~14.3 kHz safely.
        const int steps=std::max(1,int(std::ceil(std::min(model6581?cutoff6581(2047.):cutoff8580(2047.),sr*.42)/(sr*.13))));
        const double f0=clamp(2.*std::sin(pi*cutoff/(sr*steps)),0.00015,0.98);
        const double damping=(1.-0.60*clamp(resonanceOffset,0.,1.))*clamp(model6581?1.30-resNorm*0.36:1.16-resNorm*0.90,
                                   model6581?1.06:0.62,1.55);
        // Prewarp the native Euler BP centre, whose digital peak otherwise
        // drifts upward with frequency and damping. Solve r^4+d*f0*r=1
        // (f=f0*r) using three fixed Newton steps. Both retain native Euler states.
        double f=f0;
        {const double a=damping*f0;double r=1.;for(int i=0;i<3;++i){const double r2=r*r;r-=(r2*r2+a*r-1.)/(4.*r2*r+a);}f*=r;}
        // Correct the held-input substep response near Nyquist. The fitted
        // quadratic approximates the linear two-integrator BP peak correction.
        if(model6581&&steps>1){const double u=cutoff/sr;f*=1.-(steps==2?.76:1.04)*u*u;}
        const double lossScale=44100./sr;
        const double stateLoss=model6581?1.-(0.00220+resNorm*0.00055)*lossScale:0.99980;
        const double bodyF=clamp(2.*std::sin(pi*135./sr),0.0001,0.20);
        const double bodyAmount=model6581?0.22*std::pow(1.-cutNorm,2.35):0.;
        // Update order is essential: hp from previous lp/bp, then bp, then lp.
        const double subLoss=model6581?1.-(1.-stateLoss)/steps:steps==1?0.99980:steps==2?0.9998999949994999:steps==3?0.999933328888395:0.9999499962495624;
        for(int sub=0;sub<steps;++sub){
            hp=input-lp-damping*bp;
            bp+=f*hp;
            lp+=f*bp;
            bp*=subLoss;lp*=subLoss;
            bp=clamp(bp,-2.5,2.5);lp=clamp(lp,-2.5,2.5);hp=clamp(hp,-2.5,2.5);
        }
        body+=bodyF*(input-body);
        if(model6581){
            bp*=1.-(0.0008+resNorm*0.00035)*lossScale;
            hp*=1.-(0.0006+resNorm*0.00025)*lossScale;
            lp*=1.-(0.0005+resNorm*0.00020)*lossScale;
        }else{
            if(std::abs(bp)>5.)bp*=0.5;
            if(std::abs(lp)>5.)lp*=0.5;
        }
        const int count=int(onLP)+int(onBP)+int(onHP);
        if(count==0)return input*(model6581?1.122018454:1.);
        double out=0.;
        if(onLP)out+=(lp+(model6581?body*bodyAmount:0.))*lpGain;
        if(onBP)out+=bp*(model6581?1.:0.94)*bpGain;
        if(onHP)out+=hp*(model6581?0.98:0.99)*hpGain;
        const double cream=1.+resNorm*0.36;
        if(model6581){
            out*=cream;
            const double invCount=1./count;
            const double modeMix=(double(onLP)*lpGain+0.70*double(onBP)*bpGain+0.36*double(onHP)*hpGain)*invCount;
            out+=bp*resNorm*(1.04+resNorm*1.56)*modeMix;
            if(onLP)out+=bp*resNorm*(0.36+resNorm*0.64)*invCount*lpGain;
            const double postCol=1.06+0.020*resNorm;
            const double postMix=0.23+0.10*resNorm;
            const double dirty=softclip(out*postCol)/postCol;
            out=out*(1.-postMix)+dirty*postMix;
            if(onLP&&onBP&&onHP)out*=1.052;
            out*=(3.45+resNorm*0.16)*1.995262315;
            out*=0.2511886432;
        }else{
            out*=cream;
            const double modeMix=(double(onLP)*lpGain+0.72*double(onBP)*bpGain+0.38*double(onHP)*hpGain)/count;
            out+=bp*resNorm*(0.24+resNorm*0.32)*modeMix;
        }
        return out;
    }
};
} // namespace biscot
