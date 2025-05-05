#include "mrf.h"
#include "scr.h"

#define FP_INT  0
#define FP_FRAC 31

static volatile TXRegs * REGS_BASE_TX = (TXRegs *)0x40002C00;
static volatile RXRegs * REGS_BASE_RX = (RXRegs *)0x40003000;

static struct{
} IternalAFEData = {};

void MRFInit(){
    TXRegs* tx_regs = (TXRegs*) REGS_BASE_TX;
    RXRegs* rx_regs = (RXRegs*) REGS_BASE_RX;
    tx_regs->MASTER = FB_MASTER;
    tx_regs->ADDR   = DF_ADDR;
    rx_regs->MASTER = LLRF_MASTER;
    rx_regs->ADDR   = F_ADDR;
}

void MRFSendDFFrac(float df){
    TXRegs* tx_regs = (TXRegs*) REGS_BASE_TX;
    int32_t df_fixed_point = (int32_t) (df * (1U << FP_FRAC));
    tx_regs->DATA = *(uint32_t*)&df_fixed_point;
}

void MRFSendDF(int32_t df){
    TXRegs* tx_regs = (TXRegs*) REGS_BASE_TX;
    tx_regs->DATA = df;
}

float MRFReadFHz(){
    return (float)MRFReadF() * 1e6 * 150 / (float)(1ULL << 32);
}

uint32_t MRFReadF(){
    RXRegs* rx_regs = (RXRegs*) REGS_BASE_RX;
    return rx_regs->DATA;
}