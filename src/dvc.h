#ifndef DVCREATOR_H
#define DVCREATOR_H

#include "dvct.h"
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

int dvc_settarget(dvc_target target); 
int dvc_setmode(dvc_mode mode); // set IR mode
int dvc_setptr(void* ir_ptr);
int dvc_setopt(dvc_optlvl opt); // set optimization severity
int64_t dvc_process();
int dvc_savefile(int64_t desc, const char* out);
int64_t dvc_getsize(int64_t)
int dvc_savemem()
#ifdef __cplusplus
}
#endif

#endif // !DVCREATOR_H
