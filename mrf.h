#ifndef _MRF_H_
#define _MRF_H_
#include "main.h"

#define FB_MASTER 0x03
#define LLRF_MASTER 0x00
#define DF_ADDR 0x00
#define F_ADDR  0x04


typedef struct{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t MASTER;
    uint32_t ADDR;
    uint32_t DATA;
} TXRegs;

typedef struct{
    uint32_t SR;
    uint32_t CR;
    uint32_t CR_S;
    uint32_t CR_C;
    uint32_t MASTER;
    uint32_t ADDR;
    uint32_t DATA;
} RXRegs;

void MRFInit();
void MRFSendDFFrac(float df);
void MRFSendDF(int32_t df);
float MRFReadFHz();
uint32_t MRFReadF();

#endif //_MRF_H_