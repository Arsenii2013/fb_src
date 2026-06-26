#ifndef _FEEDBACK_H_
#define _FEEDBACK_H_
#include "main.h"

struct feedback_desc{
    int (*feedbackDDS_SYNC)();
    int (*feedbackEvent)();
    uint32_t * params_ptr;
    uint32_t * log_ptr;
    uint32_t * flag_ptr;
};

int feedbackEvent(uint32_t ev, void*);
int feedbackDDS_SYNC(void*);
int channelTestDDS_SYNC(void*);

#endif // _FEEDBACK_H_