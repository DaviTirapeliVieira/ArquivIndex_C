// Gravação e leitura do catálogo em arquivos binários e exportação de relatório em arquivo texto.

#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "catalogo.h"

#define PASTA_DADOS    "data"
#define ARQ_COLECOES   PASTA_DADOS "/colecoes.dat"
#define ARQ_CATEGORIAS PASTA_DADOS "/categorias.dat"
#define ARQ_ARQUIVOS   PASTA_DADOS "/arquivos.dat"
#define ARQ_HISTORICO  PASTA_DADOS "/historico.dat"

#define ASSINATURA_DADOS "ARQIDX"
#define VERSAO_DADOS     1

/* Cabeçalho gravado no início de cada .dat. Permite detectar arquivo
 * corrompido ou gravado por outra versão do programa. */
typedef struct {
    char assinatura[8];
    int versao;
    int tamanhoRegistro;
    int proximoId;
    int quantidade;
} CabecalhoDados;

typedef enum {
    CARGA_OK,              /* dados lidos com sucesso */
    CARGA_PRIMEIRO_USO,    /* nenhum arquivo .dat existe ainda */
    CARGA_ERRO             /* algum arquivo existe mas não pôde ser lido */
} ResultadoCarga;

// Lê os quatro arquivos .dat para dentro do catálogo.
ResultadoCarga carregarCatalogo(Catalogo *catalogo);

// Grava os quatro arquivos .dat. Retorna 1 se tudo deu certo.
int salvarCatalogo(const Catalogo *catalogo);

/* Gera um relatório legível (.txt) com todos os dados e a matriz.
 * Retorna 1 se o arquivo foi criado com sucesso. */
int exportarRelatorio(Catalogo *catalogo, const char nomeArquivo[]);

#endif
