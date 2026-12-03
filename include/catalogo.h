/*
 * Estruturas do domínio (Coleção, Categoria, Arquivo, Histórico) e as
 * operações de cadastro, edição e exclusão. Equivale às camadas model +
 * controller da versão em Java: aqui ficam todas as regras de negócio e
 * validações. O módulo NÃO imprime nada na tela; devolve um Status que o
 * menu traduz em mensagem.
 */
#ifndef CATALOGO_H
#define CATALOGO_H

#include "data.h"

// Limites dos campos
#define TAM_NOME_ARQUIVO        150
#define TAM_TIPO_ARQUIVO        50
#define TAM_DESCRICAO_ARQUIVO   500
#define TAM_CAMINHO_ARQUIVO     400
#define TAM_NOME_COLECAO        100
#define TAM_DESCRICAO_COLECAO   300
#define TAM_NOME_CATEGORIA      60
#define TAM_COR_CATEGORIA       7     /* formato #RRGGBB */
#define TAM_CAMPO_HISTORICO     50
#define TAM_VALOR_HISTORICO     500

#define MAX_CATEGORIAS_POR_ARQUIVO 20
#define SEM_COLECAO                0  /* colecaoId = 0 significa "nenhuma coleção" */
#define CAPACIDADE_INICIAL         8  /* tamanho inicial dos vetores dinâmicos */

typedef enum {
    OP_CRIACAO = 1,
    OP_EDICAO = 2
} TipoOperacao;

// Resultado das operações.
typedef enum {
    ST_OK = 0,
    ST_NOME_VAZIO,
    ST_TIPO_VAZIO,
    ST_NOME_LONGO,
    ST_TIPO_LONGO,
    ST_DESCRICAO_LONGA,
    ST_CAMINHO_LONGO,
    ST_COR_INVALIDA,
    ST_NOME_DUPLICADO,
    ST_NAO_ENCONTRADO,
    ST_COLECAO_INEXISTENTE,
    ST_CATEGORIA_INEXISTENTE,
    ST_VINCULO_REPETIDO,
    ST_VINCULO_INEXISTENTE,
    ST_LIMITE_CATEGORIAS,
    ST_ERRO_MEMORIA
} Status;

// Entidades

typedef struct {
    int id;
    char nome[TAM_NOME_COLECAO + 1];
    char descricao[TAM_DESCRICAO_COLECAO + 1];
    Data dataCriacao;                  /* estrutura aninhada */
} Colecao;

typedef struct {
    int id;
    char nome[TAM_NOME_CATEGORIA + 1];
    char cor[TAM_COR_CATEGORIA + 1];   /* vazio = sem cor */
} Categoria;

typedef struct {
    int id;
    char nome[TAM_NOME_ARQUIVO + 1];
    char tipo[TAM_TIPO_ARQUIVO + 1];
    char descricao[TAM_DESCRICAO_ARQUIVO + 1];
    char caminho[TAM_CAMINHO_ARQUIVO + 1];
    int favorito;                      /* 1 = sim, 0 = não */
    int colecaoId;                    
    int categorias[MAX_CATEGORIAS_POR_ARQUIVO];
    int qtdCategorias;
    Data dataCriacao;                  /* estruturas aninhadas */
    Data dataModificacao;
} Arquivo;

typedef struct {
    int id;
    int arquivoId;                    
    char campoAlterado[TAM_CAMPO_HISTORICO + 1];
    char valorAnterior[TAM_VALOR_HISTORICO + 1];
    char valorNovo[TAM_VALOR_HISTORICO + 1];
    TipoOperacao tipoOperacao;
    Data dataAlteracao;
} HistoricoAlteracao;

/* Dados digitados pelo usuário para cadastrar/editar um arquivo. Usa
 * ponteiros para os textos porque o tamanho ainda não foi validado, a
 * validação acontece antes de copiar para dentro do Arquivo. */
typedef struct {
    const char *nome;
    const char *tipo;
    const char *descricao;
    const char *caminho;
    int favorito;
    int colecaoId;
    int categorias[MAX_CATEGORIAS_POR_ARQUIVO];
    int qtdCategorias;
} DadosArquivo;

// Vetores dinâmicos (crescem com realloc)

typedef struct {
    Colecao *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaColecoes;

typedef struct {
    Categoria *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaCategorias;

typedef struct {
    Arquivo *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaArquivos;

typedef struct {
    HistoricoAlteracao *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaHistorico;

// O catálogo completo agrupa as quatro listas (estruturas aninhadas).
typedef struct {
    ListaColecoes colecoes;
    ListaCategorias categorias;
    ListaArquivos arquivos;
    ListaHistorico historico;
} Catalogo;

// Ciclo de vida
void inicializarCatalogo(Catalogo *catalogo);
void liberarCatalogo(Catalogo *catalogo);

// Coleções
Status cadastrarColecao(Catalogo *catalogo, const char nome[], const char descricao[]);
Status excluirColecao(Catalogo *catalogo, int colecaoId, int *arquivosAfetados);
Colecao *buscarColecaoPorId(Catalogo *catalogo, int colecaoId);
int contarArquivosDaColecao(const Catalogo *catalogo, int colecaoId);
const char *nomeDaColecao(Catalogo *catalogo, int colecaoId);

// Categorias
Status cadastrarCategoria(Catalogo *catalogo, const char nome[], const char cor[]);
Status excluirCategoria(Catalogo *catalogo, int categoriaId, int *arquivosAfetados);
Categoria *buscarCategoriaPorId(Catalogo *catalogo, int categoriaId);
int contarArquivosDaCategoria(const Catalogo *catalogo, int categoriaId);

// Arquivos
Status cadastrarArquivo(Catalogo *catalogo, DadosArquivo dados, int *idGerado);
Status editarArquivo(Catalogo *catalogo, int arquivoId, DadosArquivo dados, int *qtdAlteracoes);
Status alternarFavorito(Catalogo *catalogo, int arquivoId, int *novoEstado);
Status vincularCategoria(Catalogo *catalogo, int arquivoId, int categoriaId);
Status desvincularCategoria(Catalogo *catalogo, int arquivoId, int categoriaId);
Status excluirArquivo(Catalogo *catalogo, int arquivoId);
Arquivo *buscarArquivoPorId(Catalogo *catalogo, int arquivoId);
int arquivoPossuiCategoria(const Arquivo *arquivo, int categoriaId);

// Histórico

/* Devolve um vetor alocado dinamicamente com ponteiros para os registros
 * do arquivo (do mais antigo ao mais recente). Quem chama deve dar free().
 * *quantidade recebe o total; vale -1 se faltou memória. */
HistoricoAlteracao **listarHistoricoDoArquivo(Catalogo *catalogo, int arquivoId, int *quantidade);

// Mensagens
const char *mensagemStatus(Status status);
const char *nomeTipoOperacao(TipoOperacao tipo);

#endif
