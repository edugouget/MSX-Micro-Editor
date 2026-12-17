/* hello.c - test file
   with a block comment */
#include <stdio.h>

int main(void)
{
    char *s = "Olá, mundo! \"MSX\"";
    int n = 0x1F + 42;
    for (n = 0; n < 10; n++) {
        printf("%d\n", n); // line comment
    }
    return 0;
}
