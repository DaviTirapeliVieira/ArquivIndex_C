// Implementação das consultas declaradas em consulta.h.

#include <stdio.h>
#include <stdlib.h>
#include "consulta.h"
#include "utilitarios.h"

#define LARGURA_ROTULO_MATRIZ 18
#define LARGURA_CELULA_MATRIZ 12

void limparFiltro(FiltroBusca *filtro) {
    filtro->texto[0] = '\0';
    filtro->tipo[0] = '\0';
    filtro->colecaoId = QUALQUER_COLECAO;
    filtro->categoriaId = QUALQUER_CATEGORIA;
    filtro->somenteFavoritos = 0;
}

int arquivoAtendeFiltro(const Arquivo *arquivo, const FiltroBusca *filtro) {
    if (filtro->texto[0] != '\0' &&
        !contemIgnorandoCaixa(arquivo->nome, filtro->texto) &&
        !contemIgnorandoCaixa(arquivo->descricao, filtro->texto)) {
        return 0;
    }
    if (filtro->tipo[0] != '\0' && compararIgnorandoCaixa(arquivo->tipo, filtro->tipo) != 0) {
        return 0;
    }
    if (filtro->colecaoId != QUALQUER_COLECAO && arquivo->colecaoId != filtro->colecaoId) {
        return 0;
    }
    if (filtro->categoriaId != QUALQUER_CATEGORIA &&
        !arquivoPossuiCategoria(arquivo, filtro->categoriaId)) {
        return 0;
    }
    if (filtro->somenteFavoritos && !arquivo->favorito) {
        return 0;
    }
    return 1;
}

Arquivo **buscarArquivos(Catalogo *catalogo, const FiltroBusca *filtro, int *quantidade) {
    Arquivo **resultado;
    int encontrados = 0;
    int i;

    *quantidade = 0;
    if (catalogo->arquivos.quantidade == 0) return NULL;

    /* Aloca o pior caso (todos os arquivos atendem); evita realocar no laço. */
    resultado = malloc((size_t)catalogo->arquivos.quantidade * sizeof(Arquivo *));
    if (resultado == NULL) {
        *quantidade = -1;
        return NULL;
    }

    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        if (arquivoAtendeFiltro(&catalogo->arquivos.itens[i], filtro)) {
            resultado[encontrados++] = &catalogo->arquivos.itens[i];
        }
    }

    if (encontrados == 0) {
        free(resultado);
        return NULL;
    }
    *quantidade = encontrados;
    return resultado;
}

static int compararArquivos(const Arquivo *a, const Arquivo *b, CriterioOrdenacao criterio) {
    int comparacao;

    switch (criterio) {
        case ORDENAR_POR_TIPO:
            comparacao = compararIgnorandoCaixa(a->tipo, b->tipo);
            break;
        case ORDENAR_POR_DATA:
            comparacao = compararDatas(a->dataModificacao, b->dataModificacao); /* structs por valor */
            break;
        case ORDENAR_POR_NOME:
        default:
            comparacao = compararIgnorandoCaixa(a->nome, b->nome);
            break;
    }
    /* Desempate pelo ID para a ordem ser sempre previsível. */
    return (comparacao != 0) ? comparacao : a->id - b->id;
}

void ordenarArquivos(Arquivo *vetor[], int quantidade, CriterioOrdenacao criterio, int crescente) {
    Arquivo *atual; /* guarda o ponteiro que está sendo inserido na posição certa */
    int i, j, comparacao;

    for (i = 1; i < quantidade; i++) {
        atual = vetor[i];
        j = i - 1;
        while (j >= 0) {
            comparacao = compararArquivos(vetor[j], atual, criterio);
            if (!crescente) comparacao = -comparacao;
            if (comparacao <= 0) break;
            vetor[j + 1] = vetor[j];
            j--;
        }
        vetor[j + 1] = atual;
    }
}

const char *nomeCriterio(CriterioOrdenacao criterio) {
    switch (criterio) {
        case ORDENAR_POR_TIPO: return "tipo";
        case ORDENAR_POR_DATA: return "data de modificação";
        case ORDENAR_POR_NOME:
        default:               return "nome";
    }
}

int **criarMatrizColecaoCategoria(Catalogo *catalogo, int *linhas, int *colunas) {
    int **matriz;
    Arquivo *arquivo;
    int i, j, linha, coluna, indiceCategoria;

    *linhas = catalogo->colecoes.quantidade + 1;    /* +1: "sem coleção" */
    *colunas = catalogo->categorias.quantidade + 1; /* +1: "sem categoria" */

    matriz = malloc((size_t)(*linhas) * sizeof(int *));
    if (matriz == NULL) return NULL;

    for (i = 0; i < *linhas; i++) {
        matriz[i] = calloc((size_t)(*colunas), sizeof(int)); /* calloc já zera */
        if (matriz[i] == NULL) {
            liberarMatriz(matriz, i); /* libera só as linhas que deram certo */
            return NULL;
        }
    }

    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        arquivo = &catalogo->arquivos.itens[i];

        linha = *linhas - 1;
        for (j = 0; j < catalogo->colecoes.quantidade; j++) {
            if (catalogo->colecoes.itens[j].id == arquivo->colecaoId) {
                linha = j;
                break;
            }
        }

        if (arquivo->qtdCategorias == 0) {
            matriz[linha][*colunas - 1]++;
            continue;
        }
        for (j = 0; j < arquivo->qtdCategorias; j++) {
            for (coluna = 0; coluna < catalogo->categorias.quantidade; coluna++) {
                if (catalogo->categorias.itens[coluna].id == arquivo->categorias[j]) {
                    indiceCategoria = coluna;
                    matriz[linha][indiceCategoria]++;
                    break;
                }
            }
        }
    }
    return matriz;
}

void liberarMatriz(int **matriz, int linhas) {
    int i;
    if (matriz == NULL) return;
    for (i = 0; i < linhas; i++) {
        free(matriz[i]);
    }
    free(matriz);
}

void escreverMatrizColecaoCategoria(FILE *saida, Catalogo *catalogo, int **matriz, int linhas, int colunas) {
    int i, j;
    int larguraTotal = LARGURA_ROTULO_MATRIZ + colunas * (LARGURA_CELULA_MATRIZ + 1);

    escreverColuna(saida, "Coleção \\ Categ.", LARGURA_ROTULO_MATRIZ);
    for (j = 0; j < colunas; j++) {
        fputc(' ', saida);
        escreverColuna(saida, (j < colunas - 1) ? catalogo->categorias.itens[j].nome : "(sem categ.)",
                       LARGURA_CELULA_MATRIZ);
    }
    fputc('\n', saida);
    escreverLinhaSeparadora(saida, '-', larguraTotal);

    for (i = 0; i < linhas; i++) {
        escreverColuna(saida, (i < linhas - 1) ? catalogo->colecoes.itens[i].nome : "(sem coleção)",
                       LARGURA_ROTULO_MATRIZ);
        for (j = 0; j < colunas; j++) {
            fprintf(saida, " %*d", LARGURA_CELULA_MATRIZ, matriz[i][j]);
        }
        fputc('\n', saida);
    }
}
