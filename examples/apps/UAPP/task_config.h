#ifndef OAD_TASK_CONFIG
#define OAD_TASK_CONFIG

/**
 * Priority of the OpenThread Stack task.
 */
#ifndef TASK_CONFIG_OT_TASK_PRIORITY
#define TASK_CONFIG_OT_TASK_PRIORITY    1
#endif

/**
 * Size of the OpenThread Stack task call stack.
 *
 * NOTE: last stack peak tested at 3280 bytes (conformance test 8.2.1 CCS
 *       toolchain 2020-6-9). Adding 20% and rounding to largest 1K for round
 *       numbers.
 */
#ifndef TASK_CONFIG_OT_TASK_STACK_SIZE
#define TASK_CONFIG_OT_TASK_STACK_SIZE  4096
#endif

/**
 * Priority of the Application task.
 */
#ifndef TASK_CONFIG_OAD_TASK_PRIORITY
#define TASK_CONFIG_OAD_TASK_PRIORITY   2
#endif

/**
 * Size of the cli task call stack.
 */
#ifndef TASK_CONFIG_OAD_TASK_STACK_SIZE
#define TASK_CONFIG_OAD_TASK_STACK_SIZE 1096
#endif

extern void OtStack_taskCreate(void);


extern void OAD_taskCreate(void);



#endif // OAD_TASK_CONFIG
