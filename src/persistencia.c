// Implementação da gravação/leitura declarada em persistencia.h.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "persistencia.h"
#include "consulta.h"
#include "utilitarios.h"

#define MAX_REGISTROS_POR_ARQUIVO 1000000 /* limite de sanidade contra arquivo corrompido */
#define SUFIXO_TEMPORARIO ".tmp"

typedef enum { LEITURA_OK, LEITURA_INEXISTENTE, LEITURA_ERRO } ResultadoLeitura;

/* Grava cabeçalho + vetor. Escreve primeiro num .tmp e só depois troca
 * pelo arquivo definitivo, se faltar energia no meio da gravação, o
 * arquivo antigo continua inteiro. */
static int gravarVetor(const char nomeArquivo[], const void *vetor, size_t tamanhoRegistro,
                       int quantidade, int proximoId) {
    char nomeTemporario[64];
    CabecalhoDados cabecalho;
    FILE *arquivo;
    int sucesso = 1;

    snprintf(nomeTemporario, sizeof(nomeTemporario), "%s%s", nomeArquivo, SUFIXO_TEMPORARIO);

    arquivo = fopen(nomeTemporario, "wb");
    if (arquivo == NULL) {
        printf("  ERRO: não foi possível criar o arquivo '%s' para gravação.\n", nomeTemporario);
        return 0;
    }

    memset(&cabecalho, 0, sizeof(cabecalho));
    copiarTexto(cabecalho.assinatura, ASSINATURA_DADOS, sizeof(cabecalho.assinatura));
    cabecalho.versao = VERSAO_DADOS;
    cabecalho.tamanhoRegistro = (int)tamanhoRegistro;
    cabecalho.proximoId = proximoId;
    cabecalho.quantidade = quantidade;

    if (fwrite(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1) {
        sucesso = 0;
    } else if (quantidade > 0 &&
               fwrite(vetor, tamanhoRegistro, (size_t)quantidade, arquivo) != (size_t)quantidade) {
        sucesso = 0;
    }

    if (fclose(arquivo) != 0) {
        sucesso = 0;
    }
    if (!sucesso) {
        printf("  ERRO: falha ao escrever os dados em '%s'.\n", nomeTemporario);
        remove(nomeTemporario);
        return 0;
    }

    remove(nomeArquivo); /* no Windows, rename falha se o destino já existir */
    if (rename(nomeTemporario, nomeArquivo) != 0) {
        printf("  ERRO: não foi possível substituir o arquivo '%s'.\n", nomeArquivo);
        return 0;
    }
    return 1;
}

// Lê cabeçalho + vetor e aloca a memória exata necessária.
static ResultadoLeitura lerVetor(const char nomeArquivo[], void **vetor, size_t tamanhoRegistro,
                                 int *quantidade, int *capacidade, int *proximoId) {
    CabecalhoDados cabecalho;
    FILE *arquivo = fopen(nomeArquivo, "rb");
    void *dados = NULL;

    if (arquivo == NULL) {
        return LEITURA_INEXISTENTE;
    }

    if (fread(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1 ||
        strcmp(cabecalho.assinatura, ASSINATURA_DADOS) != 0 ||
        cabecalho.versao != VERSAO_DADOS ||
        cabecalho.tamanhoRegistro != (int)tamanhoRegistro ||
        cabecalho.quantidade < 0 || cabecalho.quantidade > MAX_REGISTROS_POR_ARQUIVO ||
        cabecalho.proximoId < 1) {
        printf("  ERRO: o arquivo '%s' está corrompido ou é de outra versão do programa.\n", nomeArquivo);
        fclose(arquivo);
        return LEITURA_ERRO;
    }

    if (cabecalho.quantidade > 0) {
        dados = malloc((size_t)cabecalho.quantidade * tamanhoRegistro);
        if (dados == NULL) {
            printf("  ERRO: memória insuficiente para carregar '%s'.\n", nomeArquivo);
            fclose(arquivo);
            return LEITURA_ERRO;
        }
        if (fread(dados, tamanhoRegistro, (size_t)cabecalho.quantidade, arquivo) !=
            (size_t)cabecalho.quantidade) {
            printf("  ERRO: o arquivo '%s' está incompleto.\n", nomeArquivo);
            free(dados);
            fclose(arquivo);
            return LEITURA_ERRO;
        }
    }

    fclose(arquivo);
    *vetor = dados;
    *quantidade = cabecalho.quantidade;
    *capacidade = cabecalho.quantidade;
    *proximoId = cabecalho.proximoId;
    return LEITURA_OK;
}

ResultadoCarga carregarCatalogo(Catalogo *catalogo) {
    ResultadoLeitura resultados[4];
    void *vetor = NULL; /* recebe o vetor lido antes de ir para a lista certa */
    int i, inexistentes = 0;

    resultados[0] = lerVetor(ARQ_COLECOES, &vetor, sizeof(Colecao), &catalogo->colecoes.quantidade,
                             &catalogo->colecoes.capacidade, &catalogo->colecoes.proximoId);
    if (resultados[0] == LEITURA_OK) catalogo->colecoes.itens = vetor;

    vetor = NULL;
    resultados[1] = lerVetor(ARQ_CATEGORIAS, &vetor, sizeof(Categoria), &catalogo->categorias.quantidade,
                             &catalogo->categorias.capacidade, &catalogo->categorias.proximoId);
    if (resultados[1] == LEITURA_OK) catalogo->categorias.itens = vetor;

    vetor = NULL;
    resultados[2] = lerVetor(ARQ_ARQUIVOS, &vetor, sizeof(Arquivo), &catalogo->arquivos.quantidade,
                             &catalogo->arquivos.capacidade, &catalogo->arquivos.proximoId);
    if (resultados[2] == LEITURA_OK) catalogo->arquivos.itens = vetor;

    vetor = NULL;
    resultados[3] = lerVetor(ARQ_HISTORICO, &vetor, sizeof(HistoricoAlteracao), &catalogo->historico.quantidade,
                             &catalogo->historico.capacidade, &catalogo->historico.proximoId);
    if (resultados[3] == LEITURA_OK) catalogo->historico.itens = vetor;

    for (i = 0; i < 4; i++) {
        if (resultados[i] == LEITURA_ERRO) return CARGA_ERRO;
        if (resultados[i] == LEITURA_INEXISTENTE) inexistentes++;
    }
    return (inexistentes == 4) ? CARGA_PRIMEIRO_USO : CARGA_OK;
}

int salvarCatalogo(const Catalogo *catalogo) {
    int sucesso = 1;

    sucesso &= gravarVetor(ARQ_COLECOES, catalogo->colecoes.itens, sizeof(Colecao),
                           catalogo->colecoes.quantidade, catalogo->colecoes.proximoId);
    sucesso &= gravarVetor(ARQ_CATEGORIAS, catalogo->categorias.itens, sizeof(Categoria),
                           catalogo->categorias.quantidade, catalogo->categorias.proximoId);
    sucesso &= gravarVetor(ARQ_ARQUIVOS, catalogo->arquivos.itens, sizeof(Arquivo),
                           catalogo->arquivos.quantidade, catalogo->arquivos.proximoId);
    sucesso &= gravarVetor(ARQ_HISTORICO, catalogo->historico.itens, sizeof(HistoricoAlteracao),
                           catalogo->historico.quantidade, catalogo->historico.proximoId);
    return sucesso;
}

// Escreve no relatório os dados completos de um arquivo.
static void escreverArquivoNoRelatorio(FILE *saida, Catalogo *catalogo, const Arquivo *arquivo) {
    char criacao[TAM_DATA_FORMATADA];
    char modificacao[TAM_DATA_FORMATADA];
    Categoria *categoria;
    int i;

    formatarData(arquivo->dataCriacao, criacao, sizeof(criacao));
    formatarData(arquivo->dataModificacao, modificacao, sizeof(modificacao));

    fprintf(saida, "[ID %d] %s%s\n", arquivo->id, arquivo->nome, arquivo->favorito ? "  (favorito)" : "");
    fprintf(saida, "    Tipo:        %s\n", arquivo->tipo);
    fprintf(saida, "    Descrição:   %s\n", arquivo->descricao[0] ? arquivo->descricao : "-");
    fprintf(saida, "    Caminho:     %s\n", arquivo->caminho[0] ? arquivo->caminho : "-");
    fprintf(saida, "    Coleção:     %s\n", nomeDaColecao(catalogo, arquivo->colecaoId));
    fprintf(saida, "    Categorias:  ");
    if (arquivo->qtdCategorias == 0) {
        fprintf(saida, "-");
    }
    for (i = 0; i < arquivo->qtdCategorias; i++) {
        categoria = buscarCategoriaPorId(catalogo, arquivo->categorias[i]);
        fprintf(saida, "%s%s", i > 0 ? ", " : "", categoria != NULL ? categoria->nome : "?");
    }
    fprintf(saida, "\n    Criado em:   %s\n    Modificado:  %s\n\n", criacao, modificacao);
}

int exportarRelatorio(Catalogo *catalogo, const char nomeArquivo[]) {
    FILE *saida;
    FiltroBusca filtro;
    Arquivo **lista;
    int **matriz;
    int quantidade, linhas, colunas, favoritos = 0, i;
    char agora[TAM_DATA_FORMATADA];

    saida = fopen(nomeArquivo, "w");
    if (saida == NULL) {
        printf("  ERRO: não foi possível criar o arquivo '%s'.\n", nomeArquivo);
        return 0;
    }

    formatarData(obterDataAtual(), agora, sizeof(agora));
    escreverLinhaSeparadora(saida, '=', 70);
    fprintf(saida, "ArquivIndex - Relatório do acervo\nGerado em: %s\n", agora);
    escreverLinhaSeparadora(saida, '=', 70);

    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        if (catalogo->arquivos.itens[i].favorito) favoritos++;
    }
    fprintf(saida, "\nResumo: %d arquivo(s), %d favorito(s), %d coleção(ões), %d categoria(s), "
                   "%d registro(s) de histórico.\n\n",
            catalogo->arquivos.quantidade, favoritos, catalogo->colecoes.quantidade,
            catalogo->categorias.quantidade, catalogo->historico.quantidade);

    fprintf(saida, "ARQUIVOS (ordem alfabética)\n");
    escreverLinhaSeparadora(saida, '-', 70);
    limparFiltro(&filtro);
    lista = buscarArquivos(catalogo, &filtro, &quantidade);
    if (quantidade < 0) {
        fprintf(saida, "Memória insuficiente para listar os arquivos.\n\n");
    } else if (quantidade == 0) {
        fprintf(saida, "Nenhum arquivo cadastrado.\n\n");
    } else {
        ordenarArquivos(lista, quantidade, ORDENAR_POR_NOME, 1);
        for (i = 0; i < quantidade; i++) {
            escreverArquivoNoRelatorio(saida, catalogo, lista[i]);
        }
    }
    free(lista);

    fprintf(saida, "COLEÇÕES\n");
    escreverLinhaSeparadora(saida, '-', 70);
    if (catalogo->colecoes.quantidade == 0) fprintf(saida, "Nenhuma coleção cadastrada.\n");
    for (i = 0; i < catalogo->colecoes.quantidade; i++) {
        fprintf(saida, "[ID %d] %s - %d arquivo(s)\n", catalogo->colecoes.itens[i].id,
                catalogo->colecoes.itens[i].nome,
                contarArquivosDaColecao(catalogo, catalogo->colecoes.itens[i].id));
    }

    fprintf(saida, "\nCATEGORIAS\n");
    escreverLinhaSeparadora(saida, '-', 70);
    if (catalogo->categorias.quantidade == 0) fprintf(saida, "Nenhuma categoria cadastrada.\n");
    for (i = 0; i < catalogo->categorias.quantidade; i++) {
        fprintf(saida, "[ID %d] %s %s - %d arquivo(s)\n", catalogo->categorias.itens[i].id,
                catalogo->categorias.itens[i].nome, catalogo->categorias.itens[i].cor,
                contarArquivosDaCategoria(catalogo, catalogo->categorias.itens[i].id));
    }

    fprintf(saida, "\nMATRIZ COLEÇÃO x CATEGORIA (quantidade de arquivos)\n");
    escreverLinhaSeparadora(saida, '-', 70);
    matriz = criarMatrizColecaoCategoria(catalogo, &linhas, &colunas);
    if (matriz == NULL) {
        fprintf(saida, "Memória insuficiente para gerar a matriz.\n");
    } else {
        escreverMatrizColecaoCategoria(saida, catalogo, matriz, linhas, colunas);
        liberarMatriz(matriz, linhas);
    }

    if (fclose(saida) != 0) {
        printf("  ERRO: falha ao finalizar a gravação de '%s'.\n", nomeArquivo);
        return 0;
    }
    return 1;
}
