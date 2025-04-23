#ifndef _FEEDBACK_H_
#define _FEEDBACK_H_
#include "main.h"

int feedbackEvent(uint32_t ev, void*);
int feedbackDDS_SYNC(void*);
int channelTestDDS_SYNC(void*);

#endif // _FEEDBACK_H_