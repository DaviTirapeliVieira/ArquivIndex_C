// Implementação das funções de entrada e de texto declaradas em utilitarios.h.

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "utilitarios.h"

#ifdef _WIN32
#include <windows.h>
#endif

void configurarConsole(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void aparar(char texto[]) {
    int inicio = 0;
    int fim = (int)strlen(texto) - 1;
    int i;

    while (texto[inicio] != '\0' && isspace((unsigned char)texto[inicio])) {
        inicio++;
    }
    while (fim >= inicio && isspace((unsigned char)texto[fim])) {
        fim--;
    }
    for (i = 0; inicio + i <= fim; i++) {
        texto[i] = texto[inicio + i];
    }
    texto[i] = '\0';
}

int lerLinha(const char rotulo[], char destino[], int tamanho) {
    char *quebra; /* aponta para o '\n' dentro do buffer, se existir */

    if (rotulo != NULL) {
        printf("%s", rotulo);
    }
    fflush(stdout);

    if (fgets(destino, tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return -1;
    }

    quebra = strchr(destino, '\n');
    if (quebra != NULL) {
        *quebra = '\0';
    } else {
        /* A linha era maior que o buffer, descarta o resto para não
         * "vazar" para a próxima leitura. */
        int caractere;
        while ((caractere = getchar()) != '\n' && caractere != EOF) {
        }
    }

    aparar(destino);
    return (int)strlen(destino);
}

int lerInteiro(const char rotulo[], int minimo, int maximo) {
    char linha[TAM_LINHA];
    char *fimNumero;
    long valor;

    while (1) {
        if (lerLinha(rotulo, linha, TAM_LINHA) < 0) {
            /* Fim da entrada, devolve o mínimo (que nos menus é sair/cancelar). */
            printf("\n");
            return minimo;
        }
        if (linha[0] == '\0') {
            printf("  Entrada vazia. Digite um número.\n");
            continue;
        }

        valor = strtol(linha, &fimNumero, 10);
        if (*fimNumero != '\0') {
            printf("  Valor inválido: digite apenas números.\n");
            continue;
        }
        if (valor < minimo || valor > maximo) {
            printf("  Digite um valor entre %d e %d.\n", minimo, maximo);
            continue;
        }
        return (int)valor;
    }
}

int lerSimNao(const char rotulo[]) {
    char linha[TAM_LINHA];

    while (1) {
        if (lerLinha(rotulo, linha, TAM_LINHA) < 0) {
            printf("\n");
            return 0;
        }
        if (compararIgnorandoCaixa(linha, "s") == 0 || compararIgnorandoCaixa(linha, "sim") == 0) {
            return 1;
        }
        if (compararIgnorandoCaixa(linha, "n") == 0 || compararIgnorandoCaixa(linha, "nao") == 0 ||
            compararIgnorandoCaixa(linha, "não") == 0) {
            return 0;
        }
        printf("  Responda com 's' ou 'n'.\n");
    }
}

void pausar(void) {
    char linha[TAM_LINHA];
    lerLinha("\nPressione Enter para continuar...", linha, TAM_LINHA);
}

int textoVazio(const char texto[]) {
    int i;
    for (i = 0; texto[i] != '\0'; i++) {
        if (!isspace((unsigned char)texto[i])) {
            return 0;
        }
    }
    return 1;
}

void copiarTexto(char destino[], const char origem[], int tamanho) {
    strncpy(destino, origem, (size_t)tamanho - 1);
    destino[tamanho - 1] = '\0';
}

int compararIgnorandoCaixa(const char a[], const char b[]) {
    int i = 0;
    int diferenca;

    while (a[i] != '\0' && b[i] != '\0') {
        diferenca = tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
        if (diferenca != 0) {
            return diferenca;
        }
        i++;
    }
    return tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
}

int contemIgnorandoCaixa(const char texto[], const char trecho[]) {
    int tamanhoTexto = (int)strlen(texto);
    int tamanhoTrecho = (int)strlen(trecho);
    int i, j;

    if (tamanhoTrecho == 0) {
        return 1;
    }
    for (i = 0; i + tamanhoTrecho <= tamanhoTexto; i++) {
        for (j = 0; j < tamanhoTrecho; j++) {
            if (tolower((unsigned char)texto[i + j]) != tolower((unsigned char)trecho[j])) {
                break;
            }
        }
        if (j == tamanhoTrecho) {
            return 1;
        }
    }
    return 0;
}

/* Em UTF-8, bytes no formato 10xxxxxx continuam um caractere já iniciado;
 * por isso não contam como uma nova coluna na tela. */
static int ehContinuacaoUtf8(unsigned char byte) {
    return (byte & 0xC0) == 0x80;
}

static int contarColunas(const char texto[]) {
    int colunas = 0;
    int i;
    for (i = 0; texto[i] != '\0'; i++) {
        if (!ehContinuacaoUtf8((unsigned char)texto[i])) {
            colunas++;
        }
    }
    return colunas;
}

void escreverColuna(FILE *saida, const char texto[], int largura) {
    int colunas = contarColunas(texto);
    int colunasEscritas = 0;
    int i = 0;

    if (colunas <= largura) {
        fputs(texto, saida);
        for (i = colunas; i < largura; i++) {
            fputc(' ', saida);
        }
        return;
    }

    /* Texto longo: escreve (largura - 3) caracteres e termina com "...". */
    while (texto[i] != '\0') {
        if (!ehContinuacaoUtf8((unsigned char)texto[i])) {
            if (colunasEscritas == largura - 3) {
                break;
            }
            colunasEscritas++;
        }
        fputc(texto[i], saida);
        i++;
    }
    fputs("...", saida);
}

void escreverLinhaSeparadora(FILE *saida, char caractere, int quantidade) {
    int i;
    for (i = 0; i < quantidade; i++) {
        fputc(caractere, saida);
    }
    fputc('\n', saida);
}
