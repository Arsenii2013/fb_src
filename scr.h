#ifndef _SCR_H_
#define _SCR_H_
#include "main.h"

#define SCR_EVENTS_N 4
typedef struct
{
    int32_t offset;
    int32_t gain;
    
} calibrationCoeffs;

typedef struct
{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t AFE_ERR;
    uint32_t LOG_ERR;
    uint32_t HP_ERR;
    uint32_t reserved1[2];
    uint32_t MAX_DF;
    uint32_t MX;
    uint32_t MY;
    uint32_t GI;
    uint32_t GA;
    uint32_t START_EV;
    uint32_t reserved2[3];
    uint32_t STOP_EV;
    uint32_t reserved3[3];
    calibrationCoeffs channelCoeffs[12];
    uint32_t F;
} statusControlRegisters;

#define HP_ERR_TIME       0
#define HP_ERR_FIFO       1
#define HP_ERR_INVALID    2
#define HP_ERR_OWERFLOW   3

#define CR_CLEAR      0
#define CR_AFE_PWR    1

#define LOG_ERR_SWITCH      0
#define LOG_ERR_STARTSTOP   1
#define LOG_ERR_STOPSTOP    2
#define LOG_ERR_STARTSTART  3
#define LOG_ERR_OVERFLOW    4

void statusNotEnoughtTime();
void statusOverflowEvents();
void statusInvalidEvents();
void statusOwerflowDF();

void statusAFEStartStop();
void statusAFEStopStop();
void statusAFEStartStart();
void statusAFECallibration();
void statusAFEState(uint32_t AFEState);

void statusLogStartStop();
void statusLogStopStop();
void statusLogStartStart();
void statusLogSwitch();
void statusLogOverflow();

int controlDDS_SYNC(void*);

uint32_t controlStartEv();
uint32_t controlStopEv();

float controlMaxDF();
float controlMx();
float controlMy();
float controlGi();
float controlGa();
int32_t controlOffset(unsigned int i);
int32_t controlGain(unsigned int i);
uint32_t controlGetF();

void initSCR();
volatile statusControlRegisters * SCRegPtr();

#endif // _SCR_H_