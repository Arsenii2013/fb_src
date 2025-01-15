#ifndef _AFE_EMUL_H_
#define _AFE_EMUL_H_
#include "AFE.h"

void AFEEmulInit();
int AFEEmulDDS_SYNC(void *);
int AFEEmulEvent(uint32_t event, void*);

#endif // _AFE_EMUL_H_