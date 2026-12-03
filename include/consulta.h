/*
 * Busca combinada, ordenação e relatório em matriz. Só LÊ o catálogo:
 * nenhuma função daqui altera os dados.
 */
#ifndef CONSULTA_H
#define CONSULTA_H

#include "catalogo.h"

#define QUALQUER_COLECAO   (-1)  /* não filtrar por coleção */
#define QUALQUER_CATEGORIA 0     /* não filtrar por categoria */

typedef enum {
    ORDENAR_POR_NOME = 1,
    ORDENAR_POR_TIPO = 2,
    ORDENAR_POR_DATA = 3
} CriterioOrdenacao;

// Critérios da busca combinada. Campo vazio/neutro = não filtrar.
typedef struct {
    char texto[TAM_DESCRICAO_ARQUIVO + 1]; /* procura no nome e na descrição */
    char tipo[TAM_TIPO_ARQUIVO + 1];       /* tipo exato (sem diferenciar caixa) */
    int colecaoId;                         /* QUALQUER_COLECAO, SEM_COLECAO ou um ID */
    int categoriaId;                       /* QUALQUER_CATEGORIA ou um ID */
    int somenteFavoritos;
} FiltroBusca;

// Deixa o filtro "vazio" (sem nenhum critério).
void limparFiltro(FiltroBusca *filtro);

// Retorna 1 se o arquivo atende TODOS os critérios preenchidos.
int arquivoAtendeFiltro(const Arquivo *arquivo, const FiltroBusca *filtro);

/* Devolve um vetor alocado dinamicamente com ponteiros para os arquivos
 * encontrados. Quem chama deve dar free() no vetor (não nos arquivos).
 * *quantidade recebe o total encontrado; vale -1 se faltou memória. */
Arquivo **buscarArquivos(Catalogo *catalogo, const FiltroBusca *filtro, int *quantidade);

// Ordena o vetor de ponteiros (insertion sort). crescente: 1 ou 0.
void ordenarArquivos(Arquivo *vetor[], int quantidade, CriterioOrdenacao criterio, int crescente);

const char *nomeCriterio(CriterioOrdenacao criterio);

/* Matriz dinâmica [coleções + 1][categorias + 1] com a quantidade de
 * arquivos em cada combinação. A última linha é "sem coleção" e a última
 * coluna é "sem categoria". Devolve NULL se faltar memória. */
int **criarMatrizColecaoCategoria(Catalogo *catalogo, int *linhas, int *colunas);
void liberarMatriz(int **matriz, int linhas);

// Escreve a matriz como tabela (na tela com stdout ou num arquivo).
void escreverMatrizColecaoCategoria(FILE *saida, Catalogo *catalogo, int **matriz, int linhas, int colunas);

#endif
