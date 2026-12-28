/* Puts a copy into the queue of character copies to VRAM. Nothing reads the queue, so the copy
 * never runs. */
#ifndef IOH_SPRITE_TRANSFER_QUEUE_APPEND_HPP
#define IOH_SPRITE_TRANSFER_QUEUE_APPEND_HPP

void sprite_transfer_queue_append(void *source, void *destination, int size, int mode);

#endif
