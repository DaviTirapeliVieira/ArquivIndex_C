// Implementação das funções de data declaradas em data.h.

#include <stdio.h>
#include <time.h>
#include "data.h"

Data obterDataAtual(void) {
    Data agora = {0, 0, 0, 0, 0, 0};
    time_t segundos = time(NULL);
    struct tm *local = localtime(&segundos); /* ponteiro para a estrutura da biblioteca */

    if (local != NULL) {
        agora.dia = local->tm_mday;
        agora.mes = local->tm_mon + 1;      /* tm_mon vai de 0 a 11 */
        agora.ano = local->tm_year + 1900;  /* tm_year conta a partir de 1900 */
        agora.hora = local->tm_hour;
        agora.minuto = local->tm_min;
        agora.segundo = local->tm_sec;
    }
    return agora;
}

int compararDatas(Data a, Data b) {
    // Compara do campo mais significativo para o menos significativo.
    if (a.ano != b.ano) return a.ano - b.ano;
    if (a.mes != b.mes) return a.mes - b.mes;
    if (a.dia != b.dia) return a.dia - b.dia;
    if (a.hora != b.hora) return a.hora - b.hora;
    if (a.minuto != b.minuto) return a.minuto - b.minuto;
    return a.segundo - b.segundo;
}

void formatarData(Data d, char destino[], int tamanho) {
    snprintf(destino, (size_t)tamanho, "%02d/%02d/%04d %02d:%02d:%02d",
             d.dia, d.mes, d.ano, d.hora, d.minuto, d.segundo);
}
