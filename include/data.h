// Representação de data/hora usada em todo o sistema (criação, modificação e histórico). 

#ifndef DATA_H
#define DATA_H

// "dd/mm/aaaa hh:mm:ss" + '\0' 
#define TAM_DATA_FORMATADA 20

typedef struct {
    int dia;
    int mes;
    int ano;
    int hora;
    int minuto;
    int segundo;
} Data;

// Lê o relógio do sistema e devolve a data/hora atual.
Data obterDataAtual(void);

/* Compara duas datas recebidas POR VALOR.
 * Retorna < 0 se a < b, 0 se iguais, > 0 se a > b. */
int compararDatas(Data a, Data b);

// Escreve a data no formato dd/mm/aaaa hh:mm:ss dentro de destino.
void formatarData(Data d, char destino[], int tamanho);

#endif
