#include <stdio.h>

int main(void)
{
    FILE *file = fopen("test.txt", "w");
    if (file == NULL) {
        printf("Unable to create test.txt\n");
        return 1;
    }

    fprintf(file, "Hello from C file I/O!\n");
    fclose(file);
    return 0;
}
