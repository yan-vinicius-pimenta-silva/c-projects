#include <stdio.h>

int main(void)
{
    FILE *file = fopen("poem.txt", "r");
    if (file == NULL) {
        printf("Unable to open poem.txt\n");
        return 1;
    }

    char buffer[256];
    while (fgets(buffer, (int)sizeof buffer, file) != NULL) {
        printf("%s", buffer);
    }

    fclose(file);
    return 0;
}
