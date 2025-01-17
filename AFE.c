#include "AFE.h"
#include "PSPL.h"
#include "scr.h"
#include "ev_seq.h"

#define M_PI           3.14159265358979323846  /* pi */

static volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x40001800;
//volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x10000000;
static struct{
    int32_t Mx;
    int32_t My;
    uint32_t inited;
    uint32_t post_init;
} IternalAFEData = {0, 0, 0, 0};

void MFMPrintRegs(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    TM_PRINTF("ctrl: %x stat: %x ch0: %x ch1: %x\n\r", regs->ADC.ctrl_reg, regs->ADC.stat_reg, regs->ADC.X_Sigma_I, regs->ADC.X_Sigma_Q);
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

int32_t ADCDbgGetChannel(unsigned int ch){
    return *((int32_t*)REGS_BASE_AFE + 2 + ch);
}

int32_t ADCGetX(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    int32_t sigmaI = regs->ADC.X_Sigma_I;
    int32_t sigmaQ = regs->ADC.X_Sigma_Q;
    int32_t deltaI = regs->ADC.X_Delta_I;
    int32_t deltaQ = regs->ADC.X_Delta_Q;
    int32_t sigma  = (int32_t)sqrt_i64((int64_t)sigmaI * (int64_t)sigmaI + (int64_t)sigmaQ * (int64_t)sigmaQ);
    int32_t delta  = (int32_t)sqrt_i64((int64_t)deltaI * (int64_t)deltaI + (int64_t)deltaQ * (int64_t)deltaQ);
    int64_t delta64 = (int64_t)delta << 16;
    int32_t div = delta64 / sigma;
    int32_t res = (int32_t)(((int64_t)IternalAFEData.Mx * (int64_t)div) >> 16);
    return res;
}
int32_t ADCGetY(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    int32_t sigmaI = regs->ADC.Y_Sigma_I;
    int32_t sigmaQ = regs->ADC.Y_Sigma_Q;
    int32_t deltaI = regs->ADC.Y_Delta_I;
    int32_t deltaQ = regs->ADC.Y_Delta_Q;
    int32_t sigma  = (int32_t)sqrt_i64((int64_t)sigmaI * (int64_t)sigmaI + (int64_t)sigmaQ * (int64_t)sigmaQ);
    int32_t delta  = (int32_t)sqrt_i64((int64_t)deltaI * (int64_t)deltaI + (int64_t)deltaQ * (int64_t)deltaQ);
    int64_t delta64 = (int64_t)delta << 16;
    int32_t div = delta64 / sigma;
    int32_t res = (int32_t)(((int64_t)IternalAFEData.My * (int64_t)div) >> 16);
    return res;
}

void ADCSetMx(int32_t Mx){
    IternalAFEData.Mx = Mx;
}
void ADCSetMy(int32_t My){
    IternalAFEData.My = My;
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
    ADCSetMx(controlMx());
    ADCSetMy(controlMy());
    static uint32_t init_delay_enable = 0;
    static uint32_t init_delay = 0;
    uint32_t initDone_Pin = AFEInitDonePin();
    if(IternalAFEData.post_init){
        AFEPostInit();
        IternalAFEData.post_init = 0;
    }
    if(!IternalAFEData.inited && initDone_Pin){
        init_delay_enable = 1;
    } 
    if(IternalAFEData.inited && !initDone_Pin){
        IternalAFEData.inited = 0;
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
    if(!IternalAFEData.inited){
        return 0;
    }
    return 0;
}

void AFESetNewBasePtr(AFERegs * base){
    REGS_BASE_AFE = base;
}

void AFEPostInit(){
    TM_PRINTF("afe post init\n\r");
    DDSSetFreqHz(0, 2000000.); // 2 MHz
    DDSSetInitPhaseRad(0, 0.); // 0 rad
    DDSSetFreqHz(1, 2000000.); // 2 MHz
    DDSSetInitPhaseRad(1, M_PI/2); // pi/2 rad
    DDSSetEnable(0x3);
    if(!DDSEnabled(0) || !DDSEnabled(1)){
        TM_PRINTF("ERROR: DDS not enabled\n\r");
    }
}

void AFEInit(){
    TM_PRINTF("afe init\n\r");
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    regs->SYS.ctrl_reg = 0;
    DDSSetEnable(0);
}