/*
 * Funções de entrada pelo teclado (com validação) e de tratamento de
 * strings, reutilizadas por todos os outros módulos.
 */
#ifndef UTILITARIOS_H
#define UTILITARIOS_H

#include <stdio.h>

/* Tamanho do buffer usado para ler qualquer linha digitada. É maior que
 * todos os limites dos campos, para que o texto excedente seja detectado
 * pela validação em vez de ser cortado em silêncio. */
#define TAM_LINHA 1024

// Ajusta o console do Windows para UTF-8 (acentos). No Linux não faz nada.
void configurarConsole(void);

/* Mostra o rótulo e lê uma linha inteira, sem o '\n' e sem espaços nas
 * pontas. Retorna o tamanho lido ou -1 se a entrada terminou (EOF). */
int lerLinha(const char rotulo[], char destino[], int tamanho);

// Lê um inteiro entre minimo e maximo, repetindo até ser válido.
int lerInteiro(const char rotulo[], int minimo, int maximo);

// Lê uma resposta s/n. Retorna 1 para sim e 0 para não.
int lerSimNao(const char rotulo[]);

// Espera o usuário pressionar Enter.
void pausar(void);

// Remove espaços em branco do início e do fim do texto.
void aparar(char texto[]);

// Retorna 1 se o texto estiver vazio ou contiver apenas espaços.
int textoVazio(const char texto[]);

// Copia no máximo tamanho-1 bytes e sempre termina a string com '\0'.
void copiarTexto(char destino[], const char origem[], int tamanho);

// Comparação de textos ignorando maiúsculas/minúsculas (letras ASCII).
int compararIgnorandoCaixa(const char a[], const char b[]);

// Retorna 1 se 'trecho' aparecer dentro de 'texto', ignorando a caixa.
int contemIgnorandoCaixa(const char texto[], const char trecho[]);

/* Imprime o texto ocupando exatamente 'largura' colunas: corta com "..."
 * se for maior e completa com espaços se for menor. Conta caracteres UTF-8
 * (acentuados) como uma coluna só, para as tabelas ficarem alinhadas. */
void escreverColuna(FILE *saida, const char texto[], int largura);

// Imprime uma linha formada por 'quantidade' repetições do caractere.
void escreverLinhaSeparadora(FILE *saida, char caractere, int quantidade);

#endif
