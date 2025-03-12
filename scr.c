#include "scr.h"
#ifndef TEST
#include "xil_cache.h"    
#endif

//statusControlRegisters * REGS_BASE_SCR = 0x40000000 + 0x2000;
static volatile statusControlRegisters * REGS_BASE_SCR = (statusControlRegisters *)0x3A001000;


#define FP_FRAC        17
#define FP_INT         15
#define I_OFFS_V 0.02f // Смещение нуля I в вольтах
#define Q_OFFS_V 0.02f // Смещение нуля Q в вольтах
#define I_GAIN_F 1.000f // Калибровачный коэффициент I в float
#define Q_GAIN_F 1.014f // Калибровачный коэффициент Q в float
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
    REGS_BASE_SCR->RB = 0x3f800000;
    REGS_BASE_SCR->MX = 0x3f800000;
    REGS_BASE_SCR->MY = 0x3f800000;
    REGS_BASE_SCR->GA = 0;
    REGS_BASE_SCR->GI = 0;
    for(int i = 0; i < 12; i ++){
        REGS_BASE_SCR->channelCoeffs[i].offset = i % 2 == 0 ? I_OFFS : Q_OFFS;
        REGS_BASE_SCR->channelCoeffs[i].gain = i % 2 == 0 ? I_GAIN : Q_GAIN;
    }
    float max_df_float = 0.5;
    REGS_BASE_SCR->MAX_DF = *(uint32_t*)&max_df_float;
}

volatile statusControlRegisters * SCRegPtr(){
    return REGS_BASE_SCR;
}

void flushIfnTEST(){
    #ifndef TEST
    Xil_DCacheFlushRange((intptr_t)SCRegPtr(), sizeof(statusControlRegisters));
    #endif
}

void statusNotEnoughtTime(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->SR |= 1 << HP_ERR_TIME;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: events were not processed in one DDS_SYNC cycle\n\r");
    #endif
}

void statusOverflowEvents(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->SR |= 1 << HP_ERR_FIFO;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: event fifo overflow\n\r");
    #endif
}

void statusInvalidEvents(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->SR |= 1 << HP_ERR_INVALID;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: invalid events sequnce\n\r");
    #endif
}

void statusOwerflowDF(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->SR |= 1 << HP_ERR_OWERFLOW;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: invalid events sequnce\n\r");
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
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STARTSTOP;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: LOG: start and stop in one DDS_SYNC cycle\n\r");
    #endif
}
void statusLogStopStop(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STOPSTOP;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: LOG: try to stop stopped log\n\r");
    #endif
}
void statusLogStartStart(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_STARTSTART;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: LOG: try to start running log\n\r");
    #endif
}
void statusLogSwitch(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_SWITCH;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: LOG: try to switch bank while running\n\r");
    #endif
}


void statusLogOverflow(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    regs->LOG_ERR |= 1 << LOG_ERR_OVERFLOW;
    flushIfnTEST();
    #ifdef DEBUG
    TM_PRINTF("DEBUG: LOG: bank overflow\n\r");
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
    return *(float *)&(regs->MAX_DF);
}
float controlMx(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(float *)&(regs->MX);
}
float controlMy(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(float *)&(regs->MY);
}
float controlGi(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(float *)&(regs->GI);
}
float controlGa(){
    statusControlRegisters* regs = (statusControlRegisters*) REGS_BASE_SCR;
    return *(float *)&(regs->GA);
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
    return *(float *)&(regs->RB);
}