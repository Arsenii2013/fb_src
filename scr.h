#ifndef _SCR_H_
#define _SCR_H_
#include "main.h"

#define SCR_EVENTS_N 4
typedef struct
{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t AFE_ERR;
    uint32_t LOG_ERR;
    uint32_t HP_ERR;
    uint32_t START_EV;
    uint32_t STOP_EV;
    uint32_t MX;
    uint32_t MY;
    uint32_t GI;
    uint32_t GA;
} statusControlRegisters;

#define SR_TIME       0
#define SR_OVERFLOW   1
#define SR_INVALID    2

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

int32_t controlMx();
int32_t controlMy();
int32_t controlGi();
int32_t controlGa();

void initSCR();
volatile statusControlRegisters * SCRegPtr();

#endif // _SCR_H_