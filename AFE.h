#ifndef _AFE_H_
#define _AFE_H_
#include "main.h"

typedef struct{
    uint32_t nope_0;
    uint32_t dds_freq;
    uint32_t ph_adj_desired_phase;
    uint32_t ph_adj_pre_delay_time;
    uint32_t ph_adj_work_time;
    uint32_t ph_adj_post_delay_time;
    uint32_t init_phase;
    uint32_t nope_1[9];
    uint32_t stat_reg;
    uint32_t phase;
    uint32_t freq;
    uint32_t nope_2[13];
} DDSRegs;

typedef struct{
    uint32_t ctrl_reg;
    uint32_t stat_reg;
    uint32_t X_Sigma_I;
    uint32_t X_Sigma_Q;
    uint32_t X_Delta_I;
    uint32_t X_Delta_Q;
    uint32_t Y_Sigma_I;
    uint32_t Y_Sigma_Q;
    uint32_t Y_Delta_I;
    uint32_t Y_Delta_Q;
    uint32_t Reserved[4];
    uint32_t nope_1[18];
} ADCregs;

typedef struct{
    uint32_t ctrl_reg;
    uint32_t dds_ena_reg;
    uint32_t ph_adj_start;
    uint32_t nope_0[12];
    uint32_t stat_reg;
    uint32_t jc_status;
    uint32_t clk_sync_result_reg;
    uint32_t clk_sync_result;
    uint32_t nope_1[13];
} AFESysRegs;

#define DDS_CH_CNT 4
typedef struct{
    AFESysRegs SYS;
    DDSRegs    DDS[DDS_CH_CNT];
    ADCregs    ADC;
} AFERegs;

int32_t ADCDbgGetChannel(unsigned int ch);
int32_t ADCGetX();
int32_t ADCGetY();

int32_t ADCGetX();
int32_t ADCGetY();
void    ADCSetMx(int32_t Mx); 
void    ADCSetMy(int32_t My);

void DDSSetFreqHz(unsigned int ch, float new_freq);
void DDSSetFreq(unsigned int ch, uint32_t new_freq);
void DDSSetInitPhaseRad(unsigned int ch, float new_phase);
void DDSSetInitPhase(unsigned int ch, uint32_t new_phase);
void DDSEnableOne(unsigned int ch);
void DDSDisableOne(unsigned int ch);
void DDSSetEnable(uint32_t chs);
int  DDSEnabled(unsigned int ch);
void DDSSetupPhAdj(unsigned int ch, uint32_t phase, uint32_t pre_delay, uint32_t work_time, uint32_t post_delay);
void DDSStartPhAdj(unsigned int ch);
void DDSStopPhAdj(unsigned int ch);
void DDSSetPhAdj(uint32_t chs);
int  DDSReadyPhAdj(unsigned int ch);
uint32_t DDSGetFreq(unsigned int ch);
uint32_t DDSGetPhase(unsigned int ch);
float    DDSGetFreqHz(unsigned int ch);
float    DDSGetPhaseRad(unsigned int ch);

int AFEDDS_SYNC(void*);
int AFEEvent(uint32_t event, void*);
void AFESetNewBasePtr(AFERegs * base);
void AFEInit();
void AFEPostInit();

#endif // _AFE_H_