#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

/* init the heap - call this before using malloc/free */
void  my_init(void);
void *my_malloc(size_t size);
void  my_free(void *ptr);
void *my_realloc(void *ptr, size_t new_size);
void  my_heap_dump(void);         /* prints block list for debugging */
void  my_print_stats(void);       /* print alloc/free counters */

#endif
