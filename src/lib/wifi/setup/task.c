/* task.c: the Wi-Fi setup utility's task scheduler (overlay 6). Library code.
 *
 * The game's link dropped DWCi_TSKlFormWithWork.
 *
 * The scheduler keeps two task lists (`kind`). Each has a pool of control blocks handed out from a queue, a
 * priority-ordered list between a head (priority 0) and a tail (255) sentinel, and a queue of blocks to delete,
 * emptied after the frame's tasks ran. */
#include <stdbool.h>
#include "task.h"
#include "list.h"
#include "heap.h"
#include "deque.h"
#include <nitro.h>

typedef struct TCB
{
    ListNode node;
    void (*func)(void *, void *);
    void *work;
    u8 prio;
    bool alloc;                 /* work came from DWCi_TSKlFormWithWork's allocation */
} TCB;

typedef struct TaskList
{
    void *unused;               /* queue of the free control blocks */
    void *finished;             /* queue of the blocks to delete after this frame */
    LinkedList *list;
    TCB head;
    TCB tail;
    int size;
    bool active;
    TCB *pool;                  /* the pool */
} TaskList;

typedef struct TaskWork
{
    TaskList lists[2];
} TaskWork;

static void *formTask(int kind, void (*func)(void *, void *), void *work, u8 prio, bool alloc);
static void deleteTcb(int kind, TCB *tcb);

static const u8 POOL_SIZE[2] = { 128, 32 };
static TaskWork *MemTask;

void DWCi_TSKlInit(void)
{
    int i;

    MemTask = DWCi_HEAPlAllocEx(sizeof(TaskWork), 4);

    for (i = 0; i < 2; i++)
    {
        MemTask->lists[i].size = POOL_SIZE[i];
        MemTask->lists[i].pool = DWCi_HEAPlAllocEx(POOL_SIZE[i] * sizeof(TCB), 4);
        MemTask->lists[i].unused = DWCi_QUElFormEx(POOL_SIZE[i], MemTask->lists[i].pool, sizeof(TCB));
        MemTask->lists[i].finished = DWCi_QUElForm(POOL_SIZE[i]);
        MemTask->lists[i].list = DWCi_LSTlForm();

        MemTask->lists[i].head.prio = 0;
        MemTask->lists[i].tail.prio = 255;
        DWCi_LSTlPushFront(MemTask->lists[i].list, &MemTask->lists[i].head);
        DWCi_LSTlPushBack(MemTask->lists[i].list, &MemTask->lists[i].tail);
        MemTask->lists[i].active = true;
    }
}

void DWCi_TSKlEnd(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        DWCi_LSTlDelete(MemTask->lists[i].list);
        DWCi_QUElDelete(MemTask->lists[i].unused);
    }
    DWCi_HEAPlFree_((void **)&MemTask);
}

void DWCi_TSKlAct(int kind)
{
    TCB *t;
    int i;

    if (!MemTask->lists[kind].active)
    {
        return;
    }

    for (t = (TCB *)MemTask->lists[kind].head.node.next; t != &MemTask->lists[kind].tail; t = (TCB *)t->node.next)
    {
        t->func(t, t->work);
    }

    for (i = 0; i < MemTask->lists[kind].size; i++)
    {
        t = DWCi_QUElPopBack(MemTask->lists[kind].finished);
        if (t == NULL)
        {
            return;
        }
        deleteTcb(kind, t);
    }
}

void *DWCi_TSKlForm(int kind, void (*func)(void *, void *), void *work, u8 prio)
{
    return formTask(kind, func, work, prio, false);
}

void *DWCi_TSKlFormWithWork(int kind, void (*func)(void *, void *), u32 size, u8 priority)
{
    void *work = NULL;
    bool alloc = false;

    if (size != 0)
    {
        work = DWCi_HEAPlAllocEx(size, 4);
        alloc = true;
    }

    return formTask(kind, func, work, priority, alloc);
}

static void *formTask(int kind, void (*func)(void *, void *), void *work, u8 prio, bool alloc)
{
    TCB *tcb = DWCi_QUElPopBack(MemTask->lists[kind].unused);
    TCB *t;
    u32 irq;

    tcb->func = func;
    tcb->work = work;
    tcb->prio = prio;
    tcb->alloc = alloc;

    /* insert before the first task of a lower priority (the tail sentinel's 255 stops the walk) */
    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    t = (TCB *)MemTask->lists[kind].head.node.next;
    while (true)
    {
        if (prio < t->prio)
        {
            DWCi_LSTlInsert(t, tcb);
            break;
        }
        t = (TCB *)t->node.next;
    }
    (void)OS_EnableIrqMask(irq);

    return tcb;
}

void DWCi_TSKlChangeFunc(void *task, void (*func)(void *, void *))
{
    ((TCB *)task)->func = func;
}

/* Deletion is deferred to the end of DWCi_TSKlAct, so a task may delete itself while it runs. */
void DWCi_TSKlDelete(int kind, void *task)
{
    DWCi_QUElPushBack(MemTask->lists[kind].finished, task);
}

void DWCi_TSKlDeleteEx(int kind, void *task)
{
    deleteTcb(kind, task);
}

static void deleteTcb(int kind, TCB *tcb)
{
    if (tcb->alloc)
    {
        DWCi_HEAPlFree_(&tcb->work);
    }
    DWCi_LSTlErase(tcb);
    DWCi_QUElPushBack(MemTask->lists[kind].unused, tcb);
}

void DWCi_TSKlOperate(int kind, bool active)
{
    MemTask->lists[kind].active = active;
}
