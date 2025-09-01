#include <stdio.h>

/* imprime a tabela de conversão Fhrenheit-Celsius para fahr = 0, 20, ..., 300 */
int main(void)
{ 
     float fahr, celsius;
     int inicio, fim, incr;
     inicio = 0; //limite inferior da tabela
     fim = 300; //limite superior da tabela
     incr = 20; //incremento
     celsius = inicio;
     
     while (celsius <= fim) {
         fahr = (celsius * 1.8) + 32;
         printf("%f\t%f\n", celsius, fahr);
         celsius = celsius + incr;
       }
         
        return 0;
}       
