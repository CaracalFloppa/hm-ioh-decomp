/* task.h: the setup utility's task scheduler. A task is a function called once a frame with its work area, in
 * priority order; `kind` picks one of the two task lists. A task function takes its control block and its work
 * area, void (*)(void *, void *); a caller whose task takes fewer parameters (keyboard.c's taskStart0(void *task),
 * taskMain) converts it where it hands it over, which changes no code. */
#ifndef DWCUTIL_TKD_TASK_H_
#define DWCUTIL_TKD_TASK_H_

#include <nitro/types.h>

void DWCi_TSKlInit(void);
void DWCi_TSKlEnd(void);
void DWCi_TSKlAct(int kind);
void *DWCi_TSKlForm(int kind, void (*func)(void *, void *), void *work, u8 prio);
void *DWCi_TSKlFormWithWork(int kind, void (*func)(void *, void *), u32 size, u8 priority);
void DWCi_TSKlChangeFunc(void *task, void (*func)(void *, void *));
void DWCi_TSKlDelete(int kind, void *task);
void DWCi_TSKlDeleteEx(int kind, void *task);
void DWCi_TSKlOperate(int kind, bool active);

#endif
