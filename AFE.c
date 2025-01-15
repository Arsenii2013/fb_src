#include "AFE.h"
#include "PSPL.h"
#include "scr.h"
#include "ev_seq.h"

static volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x40001800;
//volatile AFERegs * REGS_BASE_AFE = (AFERegs *)0x10000000;
static struct{
    int32_t Mx;
    int32_t My;
} IternalAFEData = {0, 0};

void MFMPrintRegs(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    TM_PRINTF("ctrl: %x stat: %x ch0: %x ch1: %x\n\r", regs->ADC.ctrl_reg, regs->ADC.stat_reg, regs->ADC.X_Sigma_I, regs->ADC.X_Sigma_Q);
}

int64_t sqrt_i64(int64_t v) {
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

int32_t ADCGetX(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    int32_t sigmaI = regs->ADC.X_Sigma_I;
    int32_t sigmaQ = regs->ADC.X_Sigma_Q;
    int32_t sigma  = (int32_t)sqrt_i64((int64_t)sigmaI * (int64_t)sigmaI + (int64_t)sigmaQ * (int64_t)sigmaQ);
    int32_t deltaI = regs->ADC.X_Delta_I;
    int32_t deltaQ = regs->ADC.X_Delta_Q;
    int32_t delta  = (int32_t)sqrt_i64((int64_t)deltaI * (int64_t)deltaI + (int64_t)deltaQ * (int64_t)deltaQ);
    int32_t div = delta / sigma;
    return IternalAFEData.Mx * div;
}
int32_t ADCGetY(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    int32_t sigmaI = regs->ADC.Y_Sigma_I;
    int32_t sigmaQ = regs->ADC.Y_Sigma_Q;
    int64_t sigmaISq = sigmaI * sigmaI;
    int64_t sigmaQSq = sigmaQ * sigmaQ;
    int32_t sigma  = sigmaI * sigmaI + sigmaQ * sigmaQ;
    int32_t deltaI = regs->ADC.Y_Delta_I;
    int32_t deltaQ = regs->ADC.Y_Delta_Q;
    int32_t delta  = deltaI * deltaI + deltaQ * deltaQ;
    int32_t div = delta / sigma;
    return IternalAFEData.My * div;
}

void ADCSetMx(int32_t Mx){
    IternalAFEData.Mx = Mx;
}
void ADCSetMy(int32_t My){
    IternalAFEData.My = My;
}

void DDSSetFreqHz(unsigned int ch, float new_freq){ // debug, set frequency from Hz value in float
    DDSSetFreq(ch, (new_freq / 150000000.) * (2 << 32));
}

void DDSSetFreq(unsigned int ch, uint32_t new_freq){ // set frequency from MRF data
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    regs->dds_freq = new_freq;
}

uint32_t DDSGetFreq(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->freq;
}

void DDSSetInitPhaseRad(unsigned int ch, float new_phase){ // debug, set initial phase from rads value in float
    DDSSetInitPhase(ch, (new_phase / 3.1415) * (2 << 16));
}

void DDSSetInitPhase(unsigned int ch, uint32_t new_phase){ // set initial phase from raw data
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    regs->init_phase = new_phase;
}

uint32_t DDSGetInitPhase(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->phase;
}

void DDSEnable(unsigned int ch){
    AFESysRegs* regs   = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->dds_ena_reg |= 1 << ch;
}

void DDSDisable(unsigned int ch){
    AFESysRegs* regs   = &(((AFERegs*) REGS_BASE_AFE)->SYS);
    regs->dds_ena_reg &= ~(1 << ch);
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
    regs->ph_adj_start = 1 << ch;
}

int DDSReadyPhAdj(unsigned int ch){
    DDSRegs* regs = &(((AFERegs*) REGS_BASE_AFE)->DDS[ch]);
    return regs->stat_reg & 1;
}

int AFEEvent(uint32_t event, void*){
    return 0;
}

int AFEDDS_SYNC(void*){
    return 0;
}

void AFEsetNewBasePtr(AFERegs * base){
    REGS_BASE_AFE = base;
}

void AFEInit(){
    AFERegs* regs = (AFERegs*) REGS_BASE_AFE;
    ADCSetMx(1<<16); // fp 16.16
    ADCSetMy(1<<16); // fp 16.16
    DDSSetFreqHz(0, 1000000.); // 1 MHz
    DDSSetInitPhaseRad(0, 0.); // 0 rad
    DDSEnable(0);
    if(!DDSEnabled(0)){
        TM_PRINTF("ERROR: DDS not enabled");
    }
}