/*
 * test_allocator.c - tests for the custom allocator
 */

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "allocator.h"

int main(void) {
    printf("testing custom allocator\n\n");

    /* ---- basic allocation ---- */
    my_init();

    char *a = (char *)my_malloc(100);
    char *b = (char *)my_malloc(200);
    char *c = (char *)my_malloc(50);

    assert(a != NULL);
    assert(b != NULL);
    assert(c != NULL);

    /* make sure we can actually write to the memory */
    strcpy(a, "hello from block A");
    strcpy(b, "block B here");
    strcpy(c, "C");
    assert(strcmp(a, "hello from block A") == 0);
    assert(strcmp(b, "block B here") == 0);

    printf("allocated 3 blocks OK\n");
    my_heap_dump();

    /* free middle block */
    my_free(b);
    printf("freed middle block\n");
    my_heap_dump();

    /* free c which is right next to b -> they should merge */
    my_free(c);
    printf("freed c (adjacent to b), checking coalesce...\n");
    my_heap_dump();

    /* reuse merged space */
    char *d = (char *)my_malloc(240);
    assert(d != NULL);
    strcpy(d, "reused the merged space");
    printf("allocated 240 bytes into merged area: \"%s\"\n", d);
    my_heap_dump();

    /* -- edge cases -- */
    printf("\nedge cases:\n");

    void *z = my_malloc(0);
    assert(z == NULL);
    printf("  malloc(0) -> NULL, ok\n");

    my_free(NULL);
    printf("  free(NULL) didnt crash\n");

    void *big = my_malloc(8000);
    assert(big == NULL);
    printf("  malloc(8000) -> NULL (too big), ok\n");

    /* -- realloc -- */
    printf("\nrealloc tests:\n");

    char *r = (char *)my_malloc(32);
    assert(r != NULL);
    strcpy(r, "original data");

    r = (char *)my_realloc(r, 128);
    assert(r != NULL);
    assert(strcmp(r, "original data") == 0);
    printf("  grew 32->128, data intact: \"%s\"\n", r);

    r = (char *)my_realloc(r, 16);
    assert(r != NULL);
    printf("  shrink 128->16 ok\n");

    char *rn = (char *)my_realloc(NULL, 64);
    assert(rn != NULL);
    printf("  realloc(NULL, 64) works\n");

    void *rf = my_realloc(rn, 0);
    assert(rf == NULL);
    printf("  realloc(ptr, 0) freed it\n");

    /* cleanup */
    my_free(a);
    my_free(d);
    my_free(r);

    printf("\nfinal state:\n");
    my_heap_dump();
    my_print_stats();

    printf("done, all tests passed\n");
    return 0;
}
