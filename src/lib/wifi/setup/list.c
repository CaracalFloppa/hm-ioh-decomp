/* list.c: the Wi-Fi setup utility's doubly linked list (overlay 6). Library code. Nodes are linked in and out
 * with the V-blank interrupt masked. */
#include "list.h"
#include "heap.h"
#include <nitro.h>

LinkedList *DWCi_LSTlForm(void)
{
    LinkedList *list = DWCi_HEAPlAllocEx(sizeof(LinkedList), 4);

    list->head.prev = NULL;
    list->head.next = &list->tail;
    list->tail.prev = &list->head;
    list->tail.next = NULL;
    return list;
}

void DWCi_LSTlDelete(LinkedList *list)
{
    DWCi_HEAPlFree_((void **)&list);
}

void DWCi_LSTlErase(void *ob)
{
    ListNode *node = ob;
    OSIrqMask irq = OS_DisableIrqMask(OS_IE_V_BLANK);

    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->next = NULL;
    node->prev = NULL;
    OS_EnableIrqMask(irq);
}

/* Links `ob` in front of `pos`. */
void DWCi_LSTlInsert(void *pos, void *ob)
{
    ListNode *next = pos;
    ListNode *node = ob;
    OSIrqMask irq = OS_DisableIrqMask(OS_IE_V_BLANK);

    next->prev->next = node;
    node->prev = next->prev;
    node->next = next;
    next->prev = node;
    OS_EnableIrqMask(irq);
}

void DWCi_LSTlPushBack(LinkedList *list, void *ob)
{
    DWCi_LSTlInsert(&list->tail, ob);
}

void DWCi_LSTlPushFront(LinkedList *list, void *ob)
{
    DWCi_LSTlInsert(list->head.next, ob);
}
