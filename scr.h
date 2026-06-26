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
    float    R0;
    float    RB;
    float    MX;
    float    MY;
    float    GA;
    float    GI;
    float    GP;
    uint32_t DELAY;
    float    MAX_DF;
    uint32_t F_MULT;
} fbCoeffs;

typedef struct 
{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t AFE_ERR; // 0x10
    uint32_t LOG_ERR;
    uint32_t HP_ERR;
    uint32_t reserved1[7];
/*
    uint32_t R0;
    uint32_t MAX_DF;  // 0x20
    uint32_t RB;
    uint32_t MX;
    uint32_t MY;
    uint32_t GI;      // 0x30
    uint32_t GA;*/
    uint32_t START_EV;
    uint32_t reserved2[3];
    /*
    uint32_t DELAY;
    uint32_t GP;      // 0x40
    uint32_t F_MULT;
    */
    uint32_t STOP_EV;
    uint32_t reserved3[3];
    calibrationCoeffs channelCoeffs[12];  // 0x58
    uint32_t reserved4[18];

    fbCoeffs fb_coeffs; // 0x100
} statusControlRegisters;

#define SR_RUN              0
#define SR_ERROR            2
#define SR_INITDONE         3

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

#define AFE_ERR_X_CURR_ZERO      0
#define AFE_ERR_Y_CURR_ZERO      1
#define AFE_ERR_R_CURR_ZERO      2
#define AFE_ERR_X_SIGN_UNDEFINED 3
#define AFE_ERR_Y_SIGN_UNDEFINED 4

void statusRun(uint32_t state);
void statusAFEInitdone(uint32_t state);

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

void statusAFEXZero();
void statusAFEYZero();
void statusAFEXSign();
void statusAFEYSign();

int controlDDS_SYNC(void*);

uint32_t controlStartEv();
uint32_t controlStopEv();

float controlMaxDF();
float controlMx();
float controlMy();
float controlGi();
float controlGa();
float controlGp();
float controlGetRB();
float controlGetR0();
uint32_t controlGetDelay();
uint32_t controlGetFMult();

int32_t controlOffset(unsigned int i);
int32_t controlGain(unsigned int i);

void initSCR();
volatile statusControlRegisters * SCRegPtr();

#endif // _SCR_H_