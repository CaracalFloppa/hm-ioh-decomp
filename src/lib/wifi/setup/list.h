/* list.h: the setup utility's doubly linked list. A list element starts with a ListNode; the list keeps a head and
 * a tail sentinel. */
#ifndef DWCUTIL_TKD_LIST_H_
#define DWCUTIL_TKD_LIST_H_

#include <nitro/types.h>

typedef struct ListNode
{
    struct ListNode *prev;
    struct ListNode *next;
} ListNode;

typedef struct tagLISTCB
{
    ListNode head;
    ListNode tail;
} LinkedList;

LinkedList *DWCi_LSTlForm(void);
void DWCi_LSTlDelete(LinkedList *list);
void DWCi_LSTlErase(void *ob);
void DWCi_LSTlInsert(void *pos, void *ob);
void DWCi_LSTlPushBack(LinkedList *list, void *ob);
void DWCi_LSTlPushFront(LinkedList *list, void *ob);

#endif
