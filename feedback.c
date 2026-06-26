#include "feedback.h"
#include "logger.h"
#include "scr.h"
#include "AFE.h"
#include "mrf.h"
#include <math.h>

static const float omega_ref = 6E3;
static const float thau_I    = 0.25E-4;
static const float tDDS_SYNC = 2E-5;


static struct{
    int32_t running;
    float g_i;
    float g_a;
    float g_p;
    float Sr;
    float ra;
    float r_prev;
    uint32_t f;
} IternalFBData = {0, 0, 0, 0, 0, 0};

int feedbackEvent(uint32_t ev, void*){
    if(ev == 0){
        return 0;
    }
    if(ev == controlStartEv()){
        IternalFBData.running = 1;
        PRINTF("feedback on\n\r");
        statusRun(1);
    }
    if(ev == controlStopEv()){
        IternalFBData.running = 0;
        statusRun(0);
    }
    return 0;
}

void iter(float r){
    IternalFBData.Sr = IternalFBData.Sr * (1 - IternalFBData.g_p) + r * omega_ref * tDDS_SYNC * IternalFBData.g_p;
    IternalFBData.ra = IternalFBData.ra - IternalFBData.ra * tDDS_SYNC / thau_I + (r - IternalFBData.r_prev);
    IternalFBData.r_prev = r;
}

float getdF(){
    return IternalFBData.g_i * IternalFBData.Sr + IternalFBData.g_a * IternalFBData.ra;
}


int feedbackDDS_SYNC(void*){
    static uint64_t i = 0 ;
    if(IternalFBData.running){
        i++;
        if(i < controlGetDelay()){
            MRFSendDFFrac(0.);
            return 0;
        }

        float X = ADCGetXF() * controlMx();//, Y = ADCGetYF() * controlMy();
        float r = X;//sqrt(X*X + Y*Y);
        r = r / controlGetRB();
        r = r - controlGetR0();
        iter(r);
        float df  = getdF();
        float f   = MRFReadFHz();
        float df_in_range;
        float df_max = controlMaxDF();

        if(fabs(df) > df_max){
            statusOwerflowDF();
            if(df >= 0) {
                MRFSendDFFrac(df_max);
                df_in_range = df_max;
            } else {
                MRFSendDFFrac(-df_max);
                df_in_range = -df_max;
            }
        }else{
            MRFSendDFFrac(df);
            df_in_range = df;
        }

        float Srm = IternalFBData.g_i * IternalFBData.Sr, ram = IternalFBData.g_a * IternalFBData.ra, pm = IternalFBData.g_p * IternalFBData.r_prev;

        logFB e = {.X = *(uint32_t *)&X, .R = *(uint32_t *)&r, .f = *(uint32_t *)&f, .df = *(uint32_t *)&df, .df_in_range = *(uint32_t *)&df_in_range,
                    .Sr = *(uint32_t *)&Srm, .ra = *(uint32_t *)&ram, .p = *(uint32_t *)&pm};
        logg(*(logEntry *) &e);
    }else {
        i=0;
        IternalFBData.g_a     = controlGa();
        IternalFBData.g_i     = controlGi();
        IternalFBData.g_p     = controlGp();
        IternalFBData.Sr      = 0.;
        IternalFBData.ra      = 0.;
        IternalFBData.r_prev  = 0.;
    }
    return 0;
}


int channelTestDDS_SYNC(void*){
    if(IternalFBData.running){
        uint32_t cfg = loggerRegPtr()->CFG;
        int32_t ch[12];
        for(int i = 0; i < 12; i ++){
            if(cfg & (1 << i)){
                ch[i] = ADCGetChannel(i);
            }
        }
        static int i = 0;
        if(i%1000 == 0){
            //PRINTF("%d %d %d %d\n\r", ch[0], ch[1], ch[2], ch[3]);
        }
        i++;
        logEntry e = {.data0 = *(uint32_t *)(ch + 0), .data1 = *(uint32_t *)(ch + 1), .data2 = *(uint32_t *)(ch + 2), .data3 = *(uint32_t *)(ch + 3), 
                      .data4 = *(uint32_t *)(ch + 4), .data5 = *(uint32_t *)(ch + 5), .data6 = *(uint32_t *)(ch + 6), .data7 = *(uint32_t *)(ch + 7), 
                      .data8 = *(uint32_t *)(ch + 8), .data9 = *(uint32_t *)(ch + 9), .data10 = *(uint32_t *)(ch + 10), .data11 = *(uint32_t *)(ch + 11), 
                      .data12 = 0};
        logg(e);
    }
    return 0;
}
