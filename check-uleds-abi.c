#include <stdio.h>
#include <stddef.h>
#include <linux/uleds.h>

int main(void)
{
    printf("struct size: %zu\n", sizeof(struct uleds_user_dev));
    printf("name offset: %zu\n",
           offsetof(struct uleds_user_dev, name));
    printf("max_brightness offset: %zu\n",
           offsetof(struct uleds_user_dev, max_brightness));
    printf("int size: %zu\n", sizeof(int));
    return 0;
}
