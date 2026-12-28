#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc == 1) {
        ui_menu();
        return EXIT_SUCCESS;
    }
    if (argc == 3 && strcmp(argv[1], "batch") == 0)
        return ui_batch(argv[2]) ? EXIT_SUCCESS : EXIT_FAILURE;
    printf("Usage:\n  %s                 interactive menu\n"
           "  %s batch FILE      run the experiment described in FILE\n", argv[0], argv[0]);
    return EXIT_FAILURE;
}
