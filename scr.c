#include "scr.h"
#ifndef TEST
#include "xil_cache.h"    
#endif

//statusControlRegisters * REGS_BASE_SCR = 0x40000000 + 0x2000;
static volatile statusControlRegisters * REGS_BASE_SCR = (statusControlRegisters *)0xFFFC1000;


#define FP_FRAC        16
#define FP_INT         16
#define I_OFFS_V 0.0f // Смещение нуля I в вольтах
#define Q_OFFS_V 0.0f // Смещение нуля Q в вольтах
#define I_GAIN_F 1.0f // Калибровачный коэффициент I в float
#define Q_GAIN_F 1.0f // Калибровачный коэффициент Q в float
#define I_OFFS (int32_t)((float)(I_OFFS_V / 3.3f) * (1U << (14 + FP_FRAC)))
#define Q_OFFS (int32_t)((float)(Q_OFFS_V / 3.3f) * (1U << (14 + FP_FRAC)))
#define I_GAIN (int32_t)(I_GAIN_F * (1 << FP_FRAC))
#define Q_GAIN (int32_t)(Q_GAIN_F * (1 << FP_FRAC))

void initSCR(){
    #ifdef TEST
        REGS_BASE_SCR = malloc(sizeof(statusControlRegisters));
        statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    #endif
    REGS_BASE_SCR->SR = 0;
    REGS_BASE_SCR->CR = 1 << CR_AFE_PWR;
    REGS_BASE_SCR->CR_S = 0;
    REGS_BASE_SCR->CR_C = 0;
    REGS_BASE_SCR->AFE_ERR = 0;
    REGS_BASE_SCR->LOG_ERR = 0;
    REGS_BASE_SCR->HP_ERR = 0;
    REGS_BASE_SCR->fb_coeffs.RB = 1.f;
    REGS_BASE_SCR->fb_coeffs.R0 = 0.f;
    REGS_BASE_SCR->fb_coeffs.MX = 1.f;
    REGS_BASE_SCR->fb_coeffs.MY = 1.f;
    REGS_BASE_SCR->fb_coeffs.GA = 0.f;
    REGS_BASE_SCR->fb_coeffs.GI = 0.f;
    REGS_BASE_SCR->fb_coeffs.GP = 0.f;
    REGS_BASE_SCR->fb_coeffs.DELAY = 0;
    REGS_BASE_SCR->fb_coeffs.MAX_DF = 0.5f;
    REGS_BASE_SCR->fb_coeffs.F_MULT = 1;
    for(int i = 0; i < 12; i ++){
        REGS_BASE_SCR->channelCoeffs[i].offset = i % 2 == 0 ? I_OFFS : Q_OFFS;
        REGS_BASE_SCR->channelCoeffs[i].gain = i % 2 == 0 ? I_GAIN : Q_GAIN;
    }
}

volatile statusControlRegisters * SCRegPtr(){
    return REGS_BASE_SCR;
}

void flushIfnTEST(){
    #ifndef TEST
    Xil_DCacheFlushRange((intptr_t)SCRegPtr(), sizeof(statusControlRegisters));
    #endif
}

void statusError(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->SR |= 1 << SR_ERROR;
    flushIfnTEST();
    #ifdef DEBUG
    //PRINTF("DEBUG: any error\n\r");
    #endif
}
void statusRun(uint32_t state){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    if(state){
        regs->SR |= 1 << SR_RUN;
    }else{
        regs->SR &= ~(1 << SR_RUN);
    }
    flushIfnTEST();
}
void statusAFEInitdone(uint32_t state){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    if(state){
        regs->SR |= 1 << SR_INITDONE;
    }else{
        regs->SR &= ~(1 << SR_INITDONE);
    }
    flushIfnTEST();
}

void statusNotEnoughtTime(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->HP_ERR |= 1 << HP_ERR_TIME;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: events were not processed in one DDS_SYNC cycle\n\r");
    #endif
}

void statusOverflowEvents(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->HP_ERR |= 1 << HP_ERR_FIFO;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: event fifo overflow\n\r");
    #endif
}

void statusInvalidEvents(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->HP_ERR |= 1 << HP_ERR_INVALID;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: invalid events sequnce\n\r");
    #endif
}

void statusOwerflowDF(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->HP_ERR |= 1 << HP_ERR_OWERFLOW;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: invalid events sequnce\n\r");
    #endif
}

int controlDDS_SYNC(void*){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    
    regs->CR |= regs->CR_S;
    regs->CR &= ~regs->CR_C;
    regs->CR_S = 0;
    regs->CR_C = 0;

    if(regs->CR & 0x1){
        regs->CR &= ~0x1;
        regs->SR = 0;
        regs->AFE_ERR = 0;
        regs->LOG_ERR = 0;
        regs->HP_ERR = 0;
    }
    return 0;
}

void statusLogStartStop(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STARTSTOP;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: LOG: start and stop in one DDS_SYNC cycle\n\r");
    #endif
}
void statusLogStopStop(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STOPSTOP;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: LOG: try to stop stopped log\n\r");
    #endif
}
void statusLogStartStart(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STARTSTART;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: LOG: try to start running log\n\r");
    #endif
}
void statusLogSwitch(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_SWITCH;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: LOG: try to switch bank while running\n\r");
    #endif
}


void statusLogOverflow(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_OVERFLOW;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: LOG: bank overflow\n\r");
    #endif
}

void statusAFEXZero(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->AFE_ERR |= 1 << AFE_ERR_X_CURR_ZERO;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: AFE: X zero\n\r");
    #endif
}

void statusAFEYZero(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->AFE_ERR |= 1 << AFE_ERR_Y_CURR_ZERO;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: AFE: Y zero\n\r");
    #endif
}

void statusAFEXSign(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->AFE_ERR |= 1 << AFE_ERR_X_SIGN_UNDEFINED;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: AFE: X sign\n\r");
    #endif
}

void statusAFEYSign(){
    statusError();
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->AFE_ERR |= 1 << AFE_ERR_Y_SIGN_UNDEFINED;
    flushIfnTEST();
    #ifdef DEBUG
    PRINTF("DEBUG: AFE: Y sign\n\r");
    #endif
}

uint32_t controlStartEv(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->START_EV;
}

uint32_t controlStopEv(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->STOP_EV;
}

float controlMaxDF(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.MAX_DF;
}
float controlMx(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.MX;
}
float controlMy(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.MY;
}
float controlGi(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.GI;
}
float controlGa(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.GA;
}
float controlGp(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.GP;
}

int32_t controlOffset(unsigned int i){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(int32_t *)&(regs->channelCoeffs[i].offset);
}
int32_t controlGain(unsigned int i){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(int32_t *)&(regs->channelCoeffs[i].gain);
}

float controlGetRB(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.RB;
}

float controlGetR0(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.R0;
}

uint32_t controlGetDelay(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.DELAY;
}


uint32_t controlGetFMult(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return regs->fb_coeffs.F_MULT;
}