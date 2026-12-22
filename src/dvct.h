#ifndef DVCREATOR_TYPES
#define DVCREATOR_TYPES

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dvc_target {
  DVC_NONE,
  DVC_FASM32, 
  DVC_FASM64, // only current target available
  DVC_SX86_64, /* selector x86_64, selects either the available x86_64 back or FASM64*/
  DVC_SX86_32, /* same */
  DVC_ARM64,
  DVC_ARM32,
  DVC_TARGET_END,
} dvc_target; 
typedef enum dvc_mode {
  DVC_IR_TOK,
  DVC_IR_STR
} dvc_mode;
typedef enum dvc_optlvl {
  DVC_NO_OPT,
  DVC_DEG1,
  DVC_DEG2,
  DVC_DEG3,
  DVC_HD1,
  DVC_HD2,
} dvc_optlvl;
typedef enum dvc_outtype {
  DVC_NOTSET,
  DVC_ASM, // generic asm
  DVC_FASM, // FASM specifically
  DVC_BINARY, // complete app,
} dvc_outtype;
#ifdef __cplusplus
}
#endif

#endif // !DVCREATOR_TYPES

