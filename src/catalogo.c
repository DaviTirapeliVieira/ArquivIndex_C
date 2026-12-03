// Implementação das regras de negócio declaradas em catalogo.h.

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "catalogo.h"
#include "utilitarios.h"

#define TEXTO_SEM_COLECAO "(nenhuma)"

// Funções auxiliares internas

/* Garante espaço para mais um item no vetor dinâmico. Se estiver cheio,
 * dobra a capacidade com realloc. Devolve o endereço (talvez novo) do
 * vetor, ou NULL se faltou memória — nesse caso o vetor antigo continua
 * válido e nada é perdido. */
static void *garantirCapacidade(void *vetor, int *capacidade, int quantidade, size_t tamanhoItem) {
    void *novoVetor;
    int novaCapacidade;

    if (quantidade < *capacidade) {
        return vetor;
    }
    novaCapacidade = (*capacidade == 0) ? CAPACIDADE_INICIAL : *capacidade * 2;
    novoVetor = realloc(vetor, (size_t)novaCapacidade * tamanhoItem);
    if (novoVetor == NULL) {
        return NULL;
    }
    *capacidade = novaCapacidade;
    return novoVetor;
}

/* Remove o item da posição 'indice' deslocando os seguintes uma casa
 * para a esquerda. Funciona para qualquer tipo de vetor. */
static void removerItem(void *vetor, int *quantidade, int indice, size_t tamanhoItem) {
    char *base = (char *)vetor; /* char* permite andar byte a byte */
    int itensDepois = *quantidade - indice - 1;

    if (itensDepois > 0) {
        memmove(base + (size_t)indice * tamanhoItem,
                base + (size_t)(indice + 1) * tamanhoItem,
                (size_t)itensDepois * tamanhoItem);
    }
    (*quantidade)--;
}

static int indiceDaColecao(const Catalogo *catalogo, int colecaoId) {
    int i;
    for (i = 0; i < catalogo->colecoes.quantidade; i++) {
        if (catalogo->colecoes.itens[i].id == colecaoId) return i;
    }
    return -1;
}

static int indiceDaCategoria(const Catalogo *catalogo, int categoriaId) {
    int i;
    for (i = 0; i < catalogo->categorias.quantidade; i++) {
        if (catalogo->categorias.itens[i].id == categoriaId) return i;
    }
    return -1;
}

static int indiceDoArquivo(const Catalogo *catalogo, int arquivoId) {
    int i;
    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        if (catalogo->arquivos.itens[i].id == arquivoId) return i;
    }
    return -1;
}

// Posição da categoria dentro do vetor de IDs do arquivo, ou -1.
static int indiceCategoriaNoArquivo(const Arquivo *arquivo, int categoriaId) {
    int i;
    for (i = 0; i < arquivo->qtdCategorias; i++) {
        if (arquivo->categorias[i] == categoriaId) return i;
    }
    return -1;
}

static void retirarCategoriaDoArquivo(Arquivo *arquivo, int posicao) {
    removerItem(arquivo->categorias, &arquivo->qtdCategorias, posicao, sizeof(int));
}

// Nome único sem diferenciar maiúsculas de minúsculas ("Fotos" == "fotos").
static int nomeColecaoExiste(const Catalogo *catalogo, const char nome[]) {
    int i;
    for (i = 0; i < catalogo->colecoes.quantidade; i++) {
        if (compararIgnorandoCaixa(catalogo->colecoes.itens[i].nome, nome) == 0) return 1;
    }
    return 0;
}

static int nomeCategoriaExiste(const Catalogo *catalogo, const char nome[]) {
    int i;
    for (i = 0; i < catalogo->categorias.quantidade; i++) {
        if (compararIgnorandoCaixa(catalogo->categorias.itens[i].nome, nome) == 0) return 1;
    }
    return 0;
}

// Cor vazia é aceita; caso contrário exige o formato #RRGGBB.
static int corValida(const char cor[]) {
    int i;
    if (cor[0] == '\0') return 1;
    if (strlen(cor) != TAM_COR_CATEGORIA || cor[0] != '#') return 0;
    for (i = 1; i < TAM_COR_CATEGORIA; i++) {
        if (!isxdigit((unsigned char)cor[i])) return 0;
    }
    return 1;
}

// Grava um registro na trilha de auditoria.
static Status registrarHistorico(Catalogo *catalogo, int arquivoId, const char campo[],
                                 const char valorAnterior[], const char valorNovo[],
                                 TipoOperacao tipo) {
    HistoricoAlteracao *vetor;
    HistoricoAlteracao *registro;

    vetor = garantirCapacidade(catalogo->historico.itens, &catalogo->historico.capacidade,
                               catalogo->historico.quantidade, sizeof(HistoricoAlteracao));
    if (vetor == NULL) return ST_ERRO_MEMORIA;
    catalogo->historico.itens = vetor;

    registro = &catalogo->historico.itens[catalogo->historico.quantidade];
    registro->id = catalogo->historico.proximoId++;
    registro->arquivoId = arquivoId;
    copiarTexto(registro->campoAlterado, campo, sizeof(registro->campoAlterado));
    copiarTexto(registro->valorAnterior, valorAnterior, sizeof(registro->valorAnterior));
    copiarTexto(registro->valorNovo, valorNovo, sizeof(registro->valorNovo));
    registro->tipoOperacao = tipo;
    registro->dataAlteracao = obterDataAtual();
    catalogo->historico.quantidade++;
    return ST_OK;
}

// Se o valor mudou registra no histórico e copia o novo valor para o campo.
static Status alterarCampoTexto(Catalogo *catalogo, Arquivo *arquivo, const char campo[],
                                char destino[], int tamanhoDestino, const char novoValor[],
                                int *qtdAlteracoes) {
    Status status;
    if (strcmp(destino, novoValor) == 0) return ST_OK;

    status = registrarHistorico(catalogo, arquivo->id, campo, destino, novoValor, OP_EDICAO);
    copiarTexto(destino, novoValor, tamanhoDestino);
    (*qtdAlteracoes)++;
    return status;
}

// Valida os dados digitados antes de qualquer gravação.
static Status validarDadosArquivo(Catalogo *catalogo, const DadosArquivo *dados) {
    int i, j;

    if (dados->nome == NULL || textoVazio(dados->nome)) return ST_NOME_VAZIO;
    if (dados->tipo == NULL || textoVazio(dados->tipo)) return ST_TIPO_VAZIO;
    if (strlen(dados->nome) > TAM_NOME_ARQUIVO) return ST_NOME_LONGO;
    if (strlen(dados->tipo) > TAM_TIPO_ARQUIVO) return ST_TIPO_LONGO;
    if (dados->descricao != NULL && strlen(dados->descricao) > TAM_DESCRICAO_ARQUIVO) return ST_DESCRICAO_LONGA;
    if (dados->caminho != NULL && strlen(dados->caminho) > TAM_CAMINHO_ARQUIVO) return ST_CAMINHO_LONGO;

    if (dados->colecaoId != SEM_COLECAO && indiceDaColecao(catalogo, dados->colecaoId) < 0) {
        return ST_COLECAO_INEXISTENTE;
    }

    if (dados->qtdCategorias > MAX_CATEGORIAS_POR_ARQUIVO) return ST_LIMITE_CATEGORIAS;
    for (i = 0; i < dados->qtdCategorias; i++) {
        if (indiceDaCategoria(catalogo, dados->categorias[i]) < 0) return ST_CATEGORIA_INEXISTENTE;
        for (j = 0; j < i; j++) {
            if (dados->categorias[j] == dados->categorias[i]) return ST_VINCULO_REPETIDO;
        }
    }
    return ST_OK;
}

// Ciclo de vida

void inicializarCatalogo(Catalogo *catalogo) {
    catalogo->colecoes.itens = NULL;
    catalogo->colecoes.quantidade = 0;
    catalogo->colecoes.capacidade = 0;
    catalogo->colecoes.proximoId = 1;

    catalogo->categorias.itens = NULL;
    catalogo->categorias.quantidade = 0;
    catalogo->categorias.capacidade = 0;
    catalogo->categorias.proximoId = 1;

    catalogo->arquivos.itens = NULL;
    catalogo->arquivos.quantidade = 0;
    catalogo->arquivos.capacidade = 0;
    catalogo->arquivos.proximoId = 1;

    catalogo->historico.itens = NULL;
    catalogo->historico.quantidade = 0;
    catalogo->historico.capacidade = 0;
    catalogo->historico.proximoId = 1;
}

void liberarCatalogo(Catalogo *catalogo) {
    free(catalogo->colecoes.itens);
    free(catalogo->categorias.itens);
    free(catalogo->arquivos.itens);
    free(catalogo->historico.itens);
    inicializarCatalogo(catalogo); /* evita ponteiros pendurados */
}

// Coleções

Status cadastrarColecao(Catalogo *catalogo, const char nome[], const char descricao[]) {
    Colecao *vetor;
    Colecao *nova;

    if (textoVazio(nome)) return ST_NOME_VAZIO;
    if (strlen(nome) > TAM_NOME_COLECAO) return ST_NOME_LONGO;
    if (strlen(descricao) > TAM_DESCRICAO_COLECAO) return ST_DESCRICAO_LONGA;
    if (nomeColecaoExiste(catalogo, nome)) return ST_NOME_DUPLICADO;

    vetor = garantirCapacidade(catalogo->colecoes.itens, &catalogo->colecoes.capacidade,
                               catalogo->colecoes.quantidade, sizeof(Colecao));
    if (vetor == NULL) return ST_ERRO_MEMORIA;
    catalogo->colecoes.itens = vetor;

    nova = &catalogo->colecoes.itens[catalogo->colecoes.quantidade];
    nova->id = catalogo->colecoes.proximoId++;
    copiarTexto(nova->nome, nome, sizeof(nova->nome));
    copiarTexto(nova->descricao, descricao, sizeof(nova->descricao));
    nova->dataCriacao = obterDataAtual();
    catalogo->colecoes.quantidade++;
    return ST_OK;
}

// Regra de integridade os arquivos da coleção NÃO são apagados; ficam em coleção
Status excluirColecao(Catalogo *catalogo, int colecaoId, int *arquivosAfetados) {
    int indice = indiceDaColecao(catalogo, colecaoId);
    Status resultado = ST_OK;
    Arquivo *arquivo;
    int i;

    *arquivosAfetados = 0;
    if (indice < 0) return ST_NAO_ENCONTRADO;

    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        arquivo = &catalogo->arquivos.itens[i];
        if (arquivo->colecaoId == colecaoId) {
            if (registrarHistorico(catalogo, arquivo->id, "coleção",
                                   catalogo->colecoes.itens[indice].nome,
                                   TEXTO_SEM_COLECAO, OP_EDICAO) != ST_OK) {
                resultado = ST_ERRO_MEMORIA;
            }
            arquivo->colecaoId = SEM_COLECAO;
            arquivo->dataModificacao = obterDataAtual();
            (*arquivosAfetados)++;
        }
    }

    removerItem(catalogo->colecoes.itens, &catalogo->colecoes.quantidade, indice, sizeof(Colecao));
    return resultado;
}

Colecao *buscarColecaoPorId(Catalogo *catalogo, int colecaoId) {
    int indice = indiceDaColecao(catalogo, colecaoId);
    return (indice < 0) ? NULL : &catalogo->colecoes.itens[indice];
}

int contarArquivosDaColecao(const Catalogo *catalogo, int colecaoId) {
    int total = 0;
    int i;
    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        if (catalogo->arquivos.itens[i].colecaoId == colecaoId) total++;
    }
    return total;
}

const char *nomeDaColecao(Catalogo *catalogo, int colecaoId) {
    Colecao *colecao = buscarColecaoPorId(catalogo, colecaoId);
    return (colecao == NULL) ? TEXTO_SEM_COLECAO : colecao->nome;
}

// Categorias

Status cadastrarCategoria(Catalogo *catalogo, const char nome[], const char cor[]) {
    Categoria *vetor;
    Categoria *nova;
    int i;

    if (textoVazio(nome)) return ST_NOME_VAZIO;
    if (strlen(nome) > TAM_NOME_CATEGORIA) return ST_NOME_LONGO;
    if (!corValida(cor)) return ST_COR_INVALIDA;
    if (nomeCategoriaExiste(catalogo, nome)) return ST_NOME_DUPLICADO;

    vetor = garantirCapacidade(catalogo->categorias.itens, &catalogo->categorias.capacidade,
                               catalogo->categorias.quantidade, sizeof(Categoria));
    if (vetor == NULL) return ST_ERRO_MEMORIA;
    catalogo->categorias.itens = vetor;

    nova = &catalogo->categorias.itens[catalogo->categorias.quantidade];
    nova->id = catalogo->categorias.proximoId++;
    copiarTexto(nova->nome, nome, sizeof(nova->nome));
    copiarTexto(nova->cor, cor, sizeof(nova->cor));
    for (i = 0; nova->cor[i] != '\0'; i++) {
        nova->cor[i] = (char)toupper((unsigned char)nova->cor[i]); /* padroniza #ef4444 -> #EF4444 */
    }
    catalogo->categorias.quantidade++;
    return ST_OK;
}

// Regra de integridade os vínculos com a categoria somem junto
 
Status excluirCategoria(Catalogo *catalogo, int categoriaId, int *arquivosAfetados) {
    int indice = indiceDaCategoria(catalogo, categoriaId);
    Status resultado = ST_OK;
    Arquivo *arquivo;
    int i, posicao;

    *arquivosAfetados = 0;
    if (indice < 0) return ST_NAO_ENCONTRADO;

    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        arquivo = &catalogo->arquivos.itens[i];
        posicao = indiceCategoriaNoArquivo(arquivo, categoriaId);
        if (posicao >= 0) {
            if (registrarHistorico(catalogo, arquivo->id, "categoria",
                                   catalogo->categorias.itens[indice].nome, "",
                                   OP_EDICAO) != ST_OK) {
                resultado = ST_ERRO_MEMORIA;
            }
            retirarCategoriaDoArquivo(arquivo, posicao);
            arquivo->dataModificacao = obterDataAtual();
            (*arquivosAfetados)++;
        }
    }

    removerItem(catalogo->categorias.itens, &catalogo->categorias.quantidade, indice, sizeof(Categoria));
    return resultado;
}

Categoria *buscarCategoriaPorId(Catalogo *catalogo, int categoriaId) {
    int indice = indiceDaCategoria(catalogo, categoriaId);
    return (indice < 0) ? NULL : &catalogo->categorias.itens[indice];
}

int contarArquivosDaCategoria(const Catalogo *catalogo, int categoriaId) {
    int total = 0;
    int i;
    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        if (arquivoPossuiCategoria(&catalogo->arquivos.itens[i], categoriaId)) total++;
    }
    return total;
}

// Arquivos

Status cadastrarArquivo(Catalogo *catalogo, DadosArquivo dados, int *idGerado) {
    Status status = validarDadosArquivo(catalogo, &dados);
    Arquivo *vetor;
    Arquivo *novo;
    int i;

    if (status != ST_OK) return status;

    vetor = garantirCapacidade(catalogo->arquivos.itens, &catalogo->arquivos.capacidade,
                               catalogo->arquivos.quantidade, sizeof(Arquivo));
    if (vetor == NULL) return ST_ERRO_MEMORIA;
    catalogo->arquivos.itens = vetor;

    novo = &catalogo->arquivos.itens[catalogo->arquivos.quantidade];
    novo->id = catalogo->arquivos.proximoId++;
    copiarTexto(novo->nome, dados.nome, sizeof(novo->nome));
    copiarTexto(novo->tipo, dados.tipo, sizeof(novo->tipo));
    copiarTexto(novo->descricao, dados.descricao == NULL ? "" : dados.descricao, sizeof(novo->descricao));
    copiarTexto(novo->caminho, dados.caminho == NULL ? "" : dados.caminho, sizeof(novo->caminho));
    novo->favorito = dados.favorito ? 1 : 0;
    novo->colecaoId = dados.colecaoId;
    novo->qtdCategorias = dados.qtdCategorias;
    for (i = 0; i < dados.qtdCategorias; i++) {
        novo->categorias[i] = dados.categorias[i];
    }
    novo->dataCriacao = obterDataAtual();
    novo->dataModificacao = novo->dataCriacao;
    catalogo->arquivos.quantidade++;

    *idGerado = novo->id;
    return registrarHistorico(catalogo, novo->id, "registro", "", "Arquivo cadastrado", OP_CRIACAO);
}

/* Compara cada campo com o valor antigo e grava UM registro de histórico
 * por campo alterado. As categorias são tratadas pelas funções de
 * vincular/desvincular, por isso são ignoradas aqui. */
Status editarArquivo(Catalogo *catalogo, int arquivoId, DadosArquivo dados, int *qtdAlteracoes) {
    Arquivo *arquivo = buscarArquivoPorId(catalogo, arquivoId);
    Status status;
    Status resultado = ST_OK;
    char colecaoAnterior[TAM_NOME_COLECAO + 1];

    *qtdAlteracoes = 0;
    if (arquivo == NULL) return ST_NAO_ENCONTRADO;

    dados.qtdCategorias = 0;
    status = validarDadosArquivo(catalogo, &dados);
    if (status != ST_OK) return status;

    status = alterarCampoTexto(catalogo, arquivo, "nome", arquivo->nome, sizeof(arquivo->nome),
                               dados.nome, qtdAlteracoes);
    if (status != ST_OK) resultado = status;
    status = alterarCampoTexto(catalogo, arquivo, "tipo", arquivo->tipo, sizeof(arquivo->tipo),
                               dados.tipo, qtdAlteracoes);
    if (status != ST_OK) resultado = status;
    status = alterarCampoTexto(catalogo, arquivo, "descrição", arquivo->descricao, sizeof(arquivo->descricao),
                               dados.descricao == NULL ? "" : dados.descricao, qtdAlteracoes);
    if (status != ST_OK) resultado = status;
    status = alterarCampoTexto(catalogo, arquivo, "caminho", arquivo->caminho, sizeof(arquivo->caminho),
                               dados.caminho == NULL ? "" : dados.caminho, qtdAlteracoes);
    if (status != ST_OK) resultado = status;

    if ((dados.favorito ? 1 : 0) != arquivo->favorito) {
        status = registrarHistorico(catalogo, arquivo->id, "favorito",
                                    arquivo->favorito ? "sim" : "não",
                                    dados.favorito ? "sim" : "não", OP_EDICAO);
        if (status != ST_OK) resultado = status;
        arquivo->favorito = dados.favorito ? 1 : 0;
        (*qtdAlteracoes)++;
    }

    if (dados.colecaoId != arquivo->colecaoId) {
        copiarTexto(colecaoAnterior, nomeDaColecao(catalogo, arquivo->colecaoId), sizeof(colecaoAnterior));
        status = registrarHistorico(catalogo, arquivo->id, "coleção", colecaoAnterior,
                                    nomeDaColecao(catalogo, dados.colecaoId), OP_EDICAO);
        if (status != ST_OK) resultado = status;
        arquivo->colecaoId = dados.colecaoId;
        (*qtdAlteracoes)++;
    }

    if (*qtdAlteracoes > 0) {
        arquivo->dataModificacao = obterDataAtual();
    }
    return resultado;
}

Status alternarFavorito(Catalogo *catalogo, int arquivoId, int *novoEstado) {
    Arquivo *arquivo = buscarArquivoPorId(catalogo, arquivoId);
    if (arquivo == NULL) return ST_NAO_ENCONTRADO;

    arquivo->favorito = !arquivo->favorito;
    arquivo->dataModificacao = obterDataAtual();
    *novoEstado = arquivo->favorito;
    return registrarHistorico(catalogo, arquivoId, "favorito",
                              arquivo->favorito ? "não" : "sim",
                              arquivo->favorito ? "sim" : "não", OP_EDICAO);
}

Status vincularCategoria(Catalogo *catalogo, int arquivoId, int categoriaId) {
    Arquivo *arquivo = buscarArquivoPorId(catalogo, arquivoId);
    Categoria *categoria = buscarCategoriaPorId(catalogo, categoriaId);

    if (arquivo == NULL) return ST_NAO_ENCONTRADO;
    if (categoria == NULL) return ST_CATEGORIA_INEXISTENTE;
    if (arquivoPossuiCategoria(arquivo, categoriaId)) return ST_VINCULO_REPETIDO;
    if (arquivo->qtdCategorias >= MAX_CATEGORIAS_POR_ARQUIVO) return ST_LIMITE_CATEGORIAS;

    arquivo->categorias[arquivo->qtdCategorias] = categoriaId;
    arquivo->qtdCategorias++;
    arquivo->dataModificacao = obterDataAtual();
    return registrarHistorico(catalogo, arquivoId, "categoria", "", categoria->nome, OP_EDICAO);
}

Status desvincularCategoria(Catalogo *catalogo, int arquivoId, int categoriaId) {
    Arquivo *arquivo = buscarArquivoPorId(catalogo, arquivoId);
    Categoria *categoria = buscarCategoriaPorId(catalogo, categoriaId);
    int posicao;

    if (arquivo == NULL) return ST_NAO_ENCONTRADO;
    if (categoria == NULL) return ST_CATEGORIA_INEXISTENTE;
    posicao = indiceCategoriaNoArquivo(arquivo, categoriaId);
    if (posicao < 0) return ST_VINCULO_INEXISTENTE;

    retirarCategoriaDoArquivo(arquivo, posicao);
    arquivo->dataModificacao = obterDataAtual();
    return registrarHistorico(catalogo, arquivoId, "categoria", categoria->nome, "", OP_EDICAO);
}

// Regra de integridade o histórico do arquivo é apagado junto (CASCADE).
Status excluirArquivo(Catalogo *catalogo, int arquivoId) {
    int indice = indiceDoArquivo(catalogo, arquivoId);
    int i;

    if (indice < 0) return ST_NAO_ENCONTRADO;

    /* Percorre de trás para frente: remover não pula nenhum elemento. */
    for (i = catalogo->historico.quantidade - 1; i >= 0; i--) {
        if (catalogo->historico.itens[i].arquivoId == arquivoId) {
            removerItem(catalogo->historico.itens, &catalogo->historico.quantidade, i,
                        sizeof(HistoricoAlteracao));
        }
    }
    removerItem(catalogo->arquivos.itens, &catalogo->arquivos.quantidade, indice, sizeof(Arquivo));
    return ST_OK;
}

Arquivo *buscarArquivoPorId(Catalogo *catalogo, int arquivoId) {
    int indice = indiceDoArquivo(catalogo, arquivoId);
    return (indice < 0) ? NULL : &catalogo->arquivos.itens[indice];
}

int arquivoPossuiCategoria(const Arquivo *arquivo, int categoriaId) {
    return indiceCategoriaNoArquivo(arquivo, categoriaId) >= 0;
}

// Histórico

HistoricoAlteracao **listarHistoricoDoArquivo(Catalogo *catalogo, int arquivoId, int *quantidade) {
    HistoricoAlteracao **resultado;
    int total = 0;
    int i;

    for (i = 0; i < catalogo->historico.quantidade; i++) {
        if (catalogo->historico.itens[i].arquivoId == arquivoId) total++;
    }
    *quantidade = total;
    if (total == 0) return NULL;

    resultado = malloc((size_t)total * sizeof(HistoricoAlteracao *));
    if (resultado == NULL) {
        *quantidade = -1;
        return NULL;
    }

    total = 0;
    for (i = 0; i < catalogo->historico.quantidade; i++) {
        if (catalogo->historico.itens[i].arquivoId == arquivoId) {
            resultado[total++] = &catalogo->historico.itens[i];
        }
    }
    return resultado;
}

// Mensagens

const char *mensagemStatus(Status status) {
    switch (status) {
        case ST_OK:                    return "Operação realizada com sucesso.";
        case ST_NOME_VAZIO:            return "O nome não pode ficar em branco.";
        case ST_TIPO_VAZIO:            return "O tipo do arquivo não pode ficar em branco.";
        case ST_NOME_LONGO:            return "O nome excede o tamanho máximo permitido.";
        case ST_TIPO_LONGO:            return "O tipo excede o tamanho máximo permitido.";
        case ST_DESCRICAO_LONGA:       return "A descrição excede o tamanho máximo permitido.";
        case ST_CAMINHO_LONGO:         return "O caminho excede o tamanho máximo permitido.";
        case ST_COR_INVALIDA:          return "A cor deve estar no formato hexadecimal, ex.: #EF4444.";
        case ST_NOME_DUPLICADO:        return "Já existe um registro com esse nome.";
        case ST_NAO_ENCONTRADO:        return "Registro não encontrado.";
        case ST_COLECAO_INEXISTENTE:   return "A coleção informada não existe.";
        case ST_CATEGORIA_INEXISTENTE: return "A categoria informada não existe.";
        case ST_VINCULO_REPETIDO:      return "Essa categoria já está vinculada a este arquivo.";
        case ST_VINCULO_INEXISTENTE:   return "Essa categoria não está vinculada a este arquivo.";
        case ST_LIMITE_CATEGORIAS:     return "O arquivo atingiu o limite de categorias vinculadas.";
        case ST_ERRO_MEMORIA:          return "Erro ao alocar memória. A operação pode ter ficado incompleta.";
    }
    return "Erro desconhecido.";
}

const char *nomeTipoOperacao(TipoOperacao tipo) {
    return (tipo == OP_CRIACAO) ? "CRIAÇÃO" : "EDIÇÃO";
}
