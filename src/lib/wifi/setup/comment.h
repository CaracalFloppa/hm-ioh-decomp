/* comment.h: the setup utility's top-screen comment. */
#ifndef DWCUTIL_COMMENT_H_
#define DWCUTIL_COMMENT_H_

#include <stdbool.h>

void DWCi_COMMENTlInit(void);
bool DWCi_COMMENTlDispEx(int messageId, int n, int num);
bool DWCi_COMMENTlDelete(void);

#endif
