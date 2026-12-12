/*
 * hello.c - example program that can be packed by exe2cpp.
 *
 * Compile it first (Dev-C++ or any C compiler), then run:
 *     python exe2cpp.py hello.exe -o hello_launcher.cpp
 */
#include <stdio.h>

int main(int argc, char **argv)
{
    int i;
    printf("Hello from the packed program!\n");
    for (i = 1; i < argc; i++) {
        printf("arg%d: %s\n", i, argv[i]);
    }
    printf("Press Enter to exit...");
    getchar();
    return 0;
}
