#include <stdio.h>
#include <stdlib.h>

int main(void) {
    void* pages[5];

    for (int i = 0; i < 5; i++) {
        pages[i] = malloc(4096);
        printf("Page %d: %p\n", i, pages[i]);
    }

    for (int i = 0; i < 5; i++) {
        free(pages[i]);
    }

    return 0;
}

//gcc -g -O0 memory.c -o memory
//./memory