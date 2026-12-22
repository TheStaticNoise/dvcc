// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 static_noise
//
// Source: https://github.com/TheStaticNoise/dvcc
// Project: dvcc
// File: dvc

#include "dvct.h"
#include <stdint.h>

dvc_target cur_target = DVC_NONE;

int dvc_targetsupported(dvc_target target) {
  switch (target) {
    case DVC_FASM64:
    case DVC_SX86_64:
      return 1;

    default:
      return 0;
  }
}
int dvc_settarget(dvc_target target) {
  if (target < DVC_TARGET_END) {
    cur_target = target;
  }
  return -1;
}
int dvc_current_targetsupported();
int dvc_setmode(dvc_mode mode); // set IR mode
int dvc_setptr(void* ir_ptr);
int dvc_setopt(dvc_optlvl opt); // set optimization severity
int64_t dvc_process();
int dvc_savefile(int64_t desc, const char* out);
int64_t dvc_getsize(int64_t);
int dvc_savemem(int64_t desc, unsigned char* mem);
