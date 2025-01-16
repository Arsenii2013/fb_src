#include "main.h"
#include "PSPL.h"
#include "logger.h"
#include "scheduler.h"
#include "AFE.h"
#include "scr.h"
#include "PSPL.h"
#include "AFE_emulator.h"
#include "ev_seq.h"

#ifdef TEST
#include "test_gen.h"
#endif

#ifndef TEST
#include "xil_cache.h"    
#endif

int DDS_SYNCPrint(void *){
    //TM_PRINTF("DDS_SYNC\n\r");
    return 0;
}
int eventPrint(uint32_t ev, void *){
    //TM_PRINTF("Event %d\n\r", ev);
    return 0;
}
int eventPrintNZero(uint32_t ev, void *){
    if(ev != 0)
        TM_PRINTF("Event %d\n\r", ev);
    return 0;
}

uint32_t appRunning = 0;

int eventApp(uint32_t ev, void*){
    if(ev == 0){
        return 0;
    }
    if(ev == controlStartEv()){
        appRunning = 1;
    }
    if(ev == controlStopEv()){
        appRunning = 0;
    }
    return 0;
}

int DDS_SYNCApp(void*){
    if(appRunning){
        int32_t X = ADCGetX();
        int32_t Y = ADCGetY();
        uint32_t f = DDSGetFreq(0);
        uint32_t ph = DDSGetInitPhase(0);

        logFB e = {.sigmaX = *(uint32_t *)&X, .deltaX = *(uint32_t *)&X, .sigmaY = *(uint32_t *)&Y, .deltaY = *(uint32_t *)&Y, .f = f, .df = ph};
        //TM_PRINTF("%x, %x, %x, %x\n\r", e.B, e.ADC, e.integral_low, e.integral_high);
        logg(*(logEntry *) &e);
    }
    return 0;
}

#ifdef TEST
void PCIELoggerSetup(){
    logRegs * regLog = loggerRegPtr();
    regLog->CFG  = 0x6;
    regLog->DCM  = 0;
    regLog->START[0] = 0x12;
    regLog->STOP[0] = 0x18;

    statusControlRegisters * regSC = SCRegPtr(); 
    regSC->B0 = 10;
    regSC->START_EV = 0x13;
    regSC->STOP_EV = 0x17;
    regSC->K_ANALOG_TO_B = 1; 
    regSC->K_B_TO_ANALOG = 1;
    regSC->MODE = MFM_MODE_ANALOG_TO_ANALOG;
}
#endif

int main()
{
    cyclicBuffer ev_buff = {.size = 0, .start = 0, .data = {0}};
    uint32_t     ev_buff_flat [FIFO_SIZE];
    #ifdef TEST
    uint32_t repeat = 0;

    uint32_t eventsN   = 5;
    uint32_t events [] = {0x12, 0x13, 0x17, 0x18, 0x20};
    uint64_t cycles [] = {0,    0,    100,  100,  120};
    testGenInit(events, cycles, eventsN, repeat);
    AFEEmulinit();
    #else
    
    init_platform();
    initPStoPL();
    TM_PRINTF("start\n\r");
    #ifdef DEBUG
    volatile uint32_t tmp = readEvent();
    TM_PRINTF("%d\n\r", tmp);
    #endif
    #endif

    initSCR();
    loggerInit();
    #ifndef TEST
    //DDS_SYNCCacheFlush(NULL);
    #endif

    schedulerRecord apps[] = {
        #ifndef DEBUG
        {.name="print", .DDS_SYNCCallback=DDS_SYNCPrint, .eventCallback=eventPrintNZero, .appData=NULL}, 
        #endif
        {.name="control", .DDS_SYNCCallback=controlDDS_SYNC, .eventCallback=NULL, .appData=NULL}, 
        //{.name="print", .DDS_SYNCCallback=NULL, .eventCallback=eventPrintNZero, .appData=NULL}, 
        
        {.name="logger", .DDS_SYNCCallback=loggerDDS_SYNC, .eventCallback=loggerEvent, .appData=NULL}, 
        //{.name="AFEEmul", .DDS_SYNCCallback=AFEEmulDDS_SYNC, .eventCallback=NULL, .appData=NULL}, 
        {.name="app", .DDS_SYNCCallback=DDS_SYNCApp, .eventCallback=eventApp, .appData=NULL}, 
        {.name="AFE", .DDS_SYNCCallback=AFEDDS_SYNC, .eventCallback=AFEEvent, .appData=NULL}, 
        #ifndef TEST
        //{.name="stop", .DDS_SYNCCallback=stopDDS_SYNC, .eventCallback=NULL, .appData=NULL}, 
        //{.name="cacheFlush", .DDS_SYNCCallback=DDS_SYNCCacheFlush, .eventCallback=NULL, .appData=NULL}, 
        #endif
        {.name="",     .DDS_SYNCCallback=NULL,          .eventCallback=NULL,       .appData=NULL}, 
    };

    schedulerSet(apps);

    #ifdef TEST
    PCIELoggerSetup();
    #endif
    #ifndef TEST
    clearEvents();
    #endif

    while (1) {
        #ifdef TEST
        testWaitDDS_SYNC();
        testReadEvents(&ev_buff);
        #else
        waitDDS_SYNC(0);
        readEvents(&ev_buff);
        #endif

        schedulerDDS_SYNC();

        uint32_t events_untill_sync = cyclicBufferReadUntillLast(&ev_buff, ev_buff_flat, 0x100);
        uint32_t sync_cnt = 0;
        //TM_PRINTF("%d\n\r", events_untill_sync);
        for(uint32_t i = 0; i < events_untill_sync; i++){
            schedulerEvent(ev_buff_flat[i] & 0xff);
            if(ev_buff_flat[i] & 0x100){
                sync_cnt++;
            }
        }   
        if(sync_cnt > 1){
            statusNotEnoughtTime();
        }

    }
    printLog();
    
    #ifndef TEST
    cleanup_platform();
    #endif
    return 0;
}
