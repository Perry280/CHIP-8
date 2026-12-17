#include "CHIP-8.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc <= 1) {
        fprintf(stderr, "CHIP-8: Error: Program file name needed.\n");
        exit(EXIT_FAILURE);
    }

    CHIP8_start(argv[1]);
    return 0;
}
