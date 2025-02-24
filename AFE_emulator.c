#include "AFE_emulator.h"
#include "math.h"

#define M_PI           3.14159265358979323846  /* pi */

static struct{
    uint32_t stepRunning;
    uint32_t timestamp_us;
    AFERegs * base;
    uint32_t (*waveformXSigmaI)(uint32_t);
    uint32_t (*waveformXSigmaQ)(uint32_t);
    uint32_t (*waveformXDeltaI)(uint32_t);
    uint32_t (*waveformXDeltaQ)(uint32_t);
    uint32_t (*waveformYSigmaI)(uint32_t);
    uint32_t (*waveformYSigmaQ)(uint32_t);
    uint32_t (*waveformYDeltaI)(uint32_t);
    uint32_t (*waveformYDeltaQ)(uint32_t);
} IternalEmulData = {0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};

// Assume that beam arrive at pi/4 
// Beam current = 2 ** 14 in term of ADC code
uint32_t waveformSigmaIQ(uint32_t usecs){
    uint32_t sigma_amplitude_code = ((1 << 14) - 1) << 16;
    return (uint32_t)((float)(sigma_amplitude_code) * sinf(M_PI/4));
}

// Assume that beam arrive at pi/4 
// Beam current = 2 ** 14 in term of ADC code
// Beam position = MAX_X / 10
uint32_t waveformDeltaIQ(uint32_t usecs){
    if(!IternalEmulData.stepRunning)
        return 0;
    uint32_t delta_amplitude_code = (((1 << 14) - 1) / 10) << 16;
    return (uint32_t)((float)(delta_amplitude_code) * sinf(M_PI/4));
}

void AFEEmulSetXWaveforms(uint32_t (*waveformSigmaI)(uint32_t), uint32_t (*waveformSigmaQ)(uint32_t),
                          uint32_t (*waveformDeltaI)(uint32_t), uint32_t (*waveformDeltaQ)(uint32_t)){
    IternalEmulData.waveformXSigmaI = waveformSigmaI;
    IternalEmulData.waveformXSigmaQ = waveformSigmaQ;
    IternalEmulData.waveformXDeltaI = waveformDeltaI;
    IternalEmulData.waveformXDeltaQ = waveformDeltaQ;
}
void AFEEmulSetYWaveforms(uint32_t (*waveformSigmaI)(uint32_t), uint32_t (*waveformSigmaQ)(uint32_t),
                          uint32_t (*waveformDeltaI)(uint32_t), uint32_t (*waveformDeltaQ)(uint32_t)){
    IternalEmulData.waveformYSigmaI = waveformSigmaI;
    IternalEmulData.waveformYSigmaQ = waveformSigmaQ;
    IternalEmulData.waveformYDeltaI = waveformDeltaI;
    IternalEmulData.waveformYDeltaQ = waveformDeltaQ;
}

void AFEEmulInit(){
    AFERegs * base = (AFERegs *) malloc(sizeof(AFERegs));
    IternalEmulData.base = base;
    AFESetNewBasePtr(base);
    base->SYS.ctrl_reg = 7;
    base->SYS.dds_ena_reg = 0xf;
    base->SYS.ph_adj_start = 0;
    base->SYS.stat_reg = 0x3;
    base->SYS.jc_status = 0x4ef;
    base->SYS.clk_sync_result_reg = 0x2;
    base->SYS.clk_sync_result = 0;
    AFEEmulSetXWaveforms(waveformSigmaIQ, waveformSigmaIQ, waveformDeltaIQ, waveformDeltaIQ);
    AFEEmulSetYWaveforms(waveformSigmaIQ, waveformSigmaIQ, waveformDeltaIQ, waveformDeltaIQ);
}

int AFEEmulDDS_SYNC(void *){
    AFERegs* regs = IternalEmulData.base;
    regs->ADC.channel[0] = IternalEmulData.waveformXSigmaI(IternalEmulData.timestamp_us);
    regs->ADC.channel[1] = IternalEmulData.waveformXSigmaQ(IternalEmulData.timestamp_us);
    regs->ADC.channel[2] = IternalEmulData.waveformXDeltaI(IternalEmulData.timestamp_us);
    regs->ADC.channel[3] = IternalEmulData.waveformXDeltaQ(IternalEmulData.timestamp_us);
    regs->ADC.channel[4] = IternalEmulData.waveformYSigmaI(IternalEmulData.timestamp_us);
    regs->ADC.channel[5] = IternalEmulData.waveformYSigmaQ(IternalEmulData.timestamp_us);
    regs->ADC.channel[6] = IternalEmulData.waveformYDeltaI(IternalEmulData.timestamp_us);
    regs->ADC.channel[7] = IternalEmulData.waveformYDeltaQ(IternalEmulData.timestamp_us);
    IternalEmulData.timestamp_us += DDS_SYNC_PRD;
    return 0;
}

#define STEP_ON_EV  0x20
#define STEP_OFF_EV 0x21

int AFEEmulEvent(uint32_t event, void*){
    if(event == STEP_ON_EV) {
        IternalEmulData.stepRunning  = 1;
        IternalEmulData.timestamp_us = 0;
    }
    if(event == STEP_OFF_EV) {
        IternalEmulData.stepRunning  = 0;
    }
    return 0;
}