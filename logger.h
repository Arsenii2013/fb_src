#ifndef _LOGGER_H_
#define _LOGGER_H_
#include "main.h"

#define BANK_NUM 2
#define BANK_MAX_SIZE 1024*1024*256/4

typedef struct
{
    uint32_t cfg;
    uint32_t dcm;
    uint32_t size;
} bankRegs;


typedef struct
{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t CFG;
    uint32_t DCM;
    uint32_t START [BANK_NUM];
    uint32_t STOP  [BANK_NUM];
    bankRegs bankRegs [BANK_NUM];
} logRegs;

#define SR_IDLE   0
#define SR_BANK   1

#define CR_MODE   0
#define CR_STOP   2
#define CR_START  3
#define CR_SWITCH 4

typedef struct
{
    uint32_t desc;
    uint32_t data0;
    uint32_t data1;
    uint32_t data2;
    uint32_t data3;
    uint32_t data4;
    uint32_t data5;
    uint32_t data6;
    uint32_t data7;
    uint32_t data8;
    uint32_t data9;
    uint32_t data10;
    uint32_t data11;
    uint32_t data12;
} logEntry;

typedef struct
{
    uint32_t desc;
    uint32_t X;
    uint32_t Y;
    uint32_t R;
    uint32_t df;
    uint32_t df_in_range;
    uint32_t f;
    uint32_t Sr;
    uint32_t ra;
    uint32_t p;
} logFB;

volatile logRegs * loggerRegPtr();
void loggerInit();
uint32_t logRunning();

void logg(logEntry e);
int loggerDDS_SYNC(void*);
int loggerEvent(uint32_t ev, void*);

void printLog();

#endif // _LOGGER_H_