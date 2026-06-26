#include "AFE.h"
#include "PSPL.h"
#include "scr.h"
#include "ev_seq.h"
#include "mrf.h"

#define M_PI           3.14159265358979323846  /* pi */
#define FP_FRAC        16
#define FP_INT         16
#define FLOAT_EPSILON 0.0001f // Volts
#define FP_EPSILON (int32_t)((float)(FLOAT_EPSILON / 3.3f) * (1U << (14 + FP_FRAC)))

#define CAL

static volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x40001800;
//volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x10000000;
static struct{
    uint32_t inited;
    uint32_t post_init;
    uint32_t DDS_freq;
} IternalAFEData = {0, 0, 0};

void MFMPrintRegs(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    PRINTF("ctrl: %x stat: %x ch0: %x ch1: %x\n\r", regs->ADC.ctrl_reg, regs->ADC.stat_reg, regs->ADC.channel[0], regs->ADC.channel[1]);
}

static int64_t sqrt_i64(int64_t v) {
    int cnt = 0;
    uint64_t b = ((uint64_t)1)<<62, q = 0, r = v;
    while (b > r) {
        b >>= 2;
        cnt ++;
    }
    while( b > 0 ) {
        uint64_t t = q + b;
        q >>= 1;           
        if( r >= t ) {     
            r -= t;        
            q += b;        
        }
        b >>= 2;
        cnt ++;
    }
    return q;
}

int32_t ADCGetChannel(unsigned int ch){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    int32_t raw_data = regs->ADC.channel[ch];
    #ifndef CAL
        return raw_data;
    #else
        int32_t sub_data = 0;
        int64_t mul_data = 0;
        sub_data = raw_data + controlOffset(ch);
        mul_data = ((int64_t)sub_data * (int64_t)controlGain(ch)) >> FP_FRAC;
        return (int32_t)mul_data;
    #endif
}

int32_t ADCGetX(){
    int32_t XmI = ADCGetChannel(0);
    int32_t XmQ = ADCGetChannel(1);
    int32_t XpI = ADCGetChannel(2);
    int32_t XpQ = ADCGetChannel(3);
    int32_t Xm  = (int32_t)sqrt_i64((int64_t)XmI * (int64_t)XmI + (int64_t)XmQ * (int64_t)XmQ);
    int32_t Xp  = (int32_t)sqrt_i64((int64_t)XpI * (int64_t)XpI + (int64_t)XpQ * (int64_t)XpQ);

    int sign = 1;
    if(Xp < 0 && Xm < 0){
        sign = -1;
    }
    if((Xp < 0 && Xm > 0) || (Xp > 0 && Xm < 0)){
        statusAFEXSign();
        return 0;
    }

    int32_t sigma = sign * (Xp + Xm);
    int32_t delta = sign * (Xp - Xm);
    if(sigma < FP_EPSILON){
        statusAFEXZero();
        return 0;
    }
    int64_t delta64 = (int64_t)delta << FP_FRAC;
    int32_t div = delta64 / sigma ;

    return div;
}
int32_t ADCGetY(){
    int32_t YmI = ADCGetChannel(4);
    int32_t YmQ = ADCGetChannel(5);
    int32_t YpI = ADCGetChannel(6);
    int32_t YpQ = ADCGetChannel(7);
    int32_t Ym  = (int32_t)sqrt_i64((int64_t)YmI * (int64_t)YmI + (int64_t)YmQ * (int64_t)YmQ);
    int32_t Yp  = (int32_t)sqrt_i64((int64_t)YpI * (int64_t)YpI + (int64_t)YpQ * (int64_t)YpQ);

    int sign = 1;
    if(Yp < 0 && Ym < 0){
        sign = -1;
    }
    if((Yp < 0 && Ym > 0) || (Yp > 0 && Ym < 0)){
        statusAFEXSign();
        return 0;
    }

    int32_t sigma = sign * (Yp + Ym);
    int32_t delta = sign * (Yp - Ym);
    if(sigma < FP_EPSILON){
        statusAFEXZero();
        return 0;
    }
    int64_t delta64 = (int64_t)delta << FP_FRAC;
    int32_t div = delta64 / sigma ;

    return div;
}

float ADCGetXF(){
    return (float)ADCGetX() / (float)(1 << FP_FRAC);
}

float ADCGetYF(){
    return (float)ADCGetY() / (float)(1 << FP_FRAC);
}

void DDSSetFreqHz(unsigned int ch, float new_freq){ // debug, set frequency from Hz value in float
    DDSSetFreq(ch, (new_freq / 150000000.) * 0xFFFFFFFFU);
}

void DDSSetFreq(unsigned int ch, uint32_t new_freq){ // set frequency from MRF data
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    regs->dds_freq = new_freq;
}

uint32_t DDSGetFreq(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->freq;
}

float DDSGetFreqHz(unsigned int ch){
    return (float)DDSGetFreq(ch) / (float)0xFFFFFFFFU * 150000000.;
}

void DDSSetInitPhaseRad(unsigned int ch, float new_phase){ // debug, set initial phase from rads value in float
    DDSSetInitPhase(ch, (new_phase / (2*M_PI)) * 0xFFFFFFFFU);
}

void DDSSetInitPhase(unsigned int ch, uint32_t new_phase){ // set initial phase from raw data
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    regs->init_phase = new_phase;
}

uint32_t DDSGetPhase(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->phase;
}

float DDSGetPhaseRad(unsigned int ch){
    return (float)DDSGetPhase(ch) / (float)0xFFFFFFFFU * M_PI;
}

void DDSEnableOne(unsigned int ch){
    AFESysRegs* regs   = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->dds_ena_reg |= 1 << ch;
}

void DDSDisableOne(unsigned int ch){
    AFESysRegs* regs   = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->dds_ena_reg &= ~(1 << ch);
}

void DDSSetEnable(uint32_t chs){
    AFESysRegs* regs  = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->dds_ena_reg = chs;
}

int DDSEnabled(unsigned int ch){
    AFESysRegs* regs   = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    return regs->dds_ena_reg & (1 << ch);
}

void DDSSetupPhAdj(unsigned int ch, uint32_t phase, uint32_t pre_delay, uint32_t work_time, uint32_t post_delay){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    regs->ph_adj_desired_phase   = phase;
    regs->ph_adj_pre_delay_time  = pre_delay;
    regs->ph_adj_work_time       = work_time;
    regs->ph_adj_post_delay_time = post_delay;
}

void DDSStartPhAdj(unsigned int ch){
    AFESysRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->ph_adj_start |= 1 << ch;
}

void DDSStopPhAdj(unsigned int ch){
    AFESysRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->ph_adj_start &= ~(1 << ch);
}

void DDSSetPhAdj(uint32_t chs){
    AFESysRegs* regs  = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->ph_adj_start = chs;
}

int DDSReadyPhAdj(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->stat_reg & 1;
}

int AFEEvent(uint32_t event, void*){
    return 0;
}

int AFEDDS_SYNC(void*){
    static uint32_t init_delay_enable = 0;
    static uint32_t init_delay = 0;
    uint32_t initDone_Pin = AFEInitDonePin();
    if(IternalAFEData.post_init){
        AFEPostInit();
        IternalAFEData.post_init = 0;
        statusAFEInitdone(1);
    }
    if(!IternalAFEData.inited && initDone_Pin){
        init_delay_enable = 1;
    } 
    if(IternalAFEData.inited && !initDone_Pin){
        IternalAFEData.inited = 0;
        statusAFEInitdone(0);
    }
    if(init_delay_enable)
        init_delay ++;
    if(init_delay == 100000){
        init_delay = 0;
        AFEInit();
        IternalAFEData.post_init = 1;
        init_delay_enable = 0;
        IternalAFEData.inited = initDone_Pin;
    }

    uint32_t DDS_freq = MRFReadF() * controlGetFMult();
    if(DDS_freq == 0){
        DDS_freq = 0x1b4e81b;
    }
    if(IternalAFEData.DDS_freq != DDS_freq) {
        DDSSetFreq(0, DDS_freq);
        DDSSetFreq(1, DDS_freq);
        IternalAFEData.DDS_freq = DDS_freq;
    }

    if(!IternalAFEData.inited){
        return 0;
    }
    return 0;
}

void AFESetNewBasePtr(AFERegs * base){
    REGS_BASE_AFE = base;
}

void AFEPostInit(){
    PRINTF("afe post init\n\r");
    DDSSetEnable(0x3);
    if(!DDSEnabled(0) || !DDSEnabled(1)){
        PRINTF("ERROR: DDS not enabled\n\r");
    }
}

void AFEInit(){
    PRINTF("afe init\n\r");
    PRINTF("%x\n\r", DDSGetFreq(0));
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    regs->SYS.ctrl_reg = 0;
    DDSSetEnable(0);
    DDSSetInitPhaseRad(0, 0.); // 0 rad
    DDSSetInitPhaseRad(1, M_PI/2); // pi/2 rad
}
