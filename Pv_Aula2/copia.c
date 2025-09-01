#include <stdio.h>

/* copia entrada para saída; la. versão*/
int main(void)
{
    int c;
    c = getchar();
    
    while (c != EOF) {
         putchar(c);
         c = getchar();
         
    }
     
    return 0;
}         
