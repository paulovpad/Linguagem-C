#include <stdio.h>

/* imprime a tabela de conversão Fhrenheit-Celsius para fahr = 0, 20, ..., 300 */
int main(void)
{ 
     int fahr, celsius;
     int
      inicio, fim, incr;
     inicio = 0; //limite inferior da tabela
     fim = 300; //limite superior da tabela
     incr = 20; //incremento
     fahr = inicio;
     
     while (fahr <= fim) {
         celsius = 5.0 / 9 * (fahr - 32);
         printf("%3.0f %10.1f/n", fahr, celsius);
         fahr = fahr + incr;
       }
         
        return 0;
}        
