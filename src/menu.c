// Implementação das telas do terminal declaradas em menu.h.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "menu.h"
#include "consulta.h"
#include "persistencia.h"
#include "utilitarios.h"

#define ARQ_RELATORIO "relatorio_arquivindex.txt"
#define TEXTO_LIMPAR  "-"   /* digitado na edição para apagar um campo opcional */

// Larguras das colunas da tabela de arquivos
#define COL_ID       5
#define COL_NOME     28
#define COL_TIPO     10
#define COL_COLECAO  16
#define COL_FAV      4
#define COL_DATA     19

// Cada menu é uma matriz de caracteres passada para exibirMenu().
static const char OPCOES_PRINCIPAL[][TAM_OPCAO] = {
    "1 - Arquivos",
    "2 - Coleções",
    "3 - Categorias",
    "4 - Busca combinada",
    "5 - Relatórios",
    "0 - Sair"
};

static const char OPCOES_ARQUIVOS[][TAM_OPCAO] = {
    "1 - Cadastrar arquivo",
    "2 - Listar arquivos (com ordenação)",
    "3 - Ver detalhes de um arquivo",
    "4 - Editar arquivo",
    "5 - Marcar/desmarcar favorito",
    "6 - Vincular categoria",
    "7 - Desvincular categoria",
    "8 - Ver histórico de alterações",
    "9 - Excluir arquivo",
    "0 - Voltar"
};

static const char OPCOES_COLECOES[][TAM_OPCAO] = {
    "1 - Cadastrar coleção",
    "2 - Listar coleções",
    "3 - Listar arquivos de uma coleção",
    "4 - Excluir coleção",
    "0 - Voltar"
};

static const char OPCOES_CATEGORIAS[][TAM_OPCAO] = {
    "1 - Cadastrar categoria",
    "2 - Listar categorias",
    "3 - Excluir categoria",
    "0 - Voltar"
};

static const char OPCOES_RELATORIOS[][TAM_OPCAO] = {
    "1 - Matriz coleção x categoria",
    "2 - Exportar relatório completo (.txt)",
    "0 - Voltar"
};

#define QTD_OPCOES(matriz) ((int)(sizeof(matriz) / sizeof((matriz)[0])))

// Funções gerais de exibição

void exibirMenu(const char titulo[], const char opcoes[][TAM_OPCAO], int qtdOpcoes) {
    int i;
    printf("\n");
    escreverLinhaSeparadora(stdout, '=', 44);
    printf("  %s\n", titulo);
    escreverLinhaSeparadora(stdout, '=', 44);
    for (i = 0; i < qtdOpcoes; i++) {
        printf("  %s\n", opcoes[i]);
    }
    escreverLinhaSeparadora(stdout, '-', 44);
}

static void mostrarResultado(Status status, const char mensagemSucesso[]) {
    if (status == ST_OK) {
        printf("\n  %s\n", mensagemSucesso);
    } else {
        printf("\n  ERRO: %s\n", mensagemStatus(status));
    }
}

/* Toda alteração é gravada em disco na hora, para não perder dados se o
 * programa for fechado de forma inesperada. */
static void salvarAposAlteracao(const Catalogo *catalogo) {
    if (!salvarCatalogo(catalogo)) {
        printf("  ATENÇÃO: a alteração foi feita, mas NÃO pôde ser salva em disco.\n");
    }
}

static void imprimirCabecalhoTabela(void) {
    printf("\n");
    escreverColuna(stdout, "ID", COL_ID);
    escreverColuna(stdout, "Nome", COL_NOME);       putchar(' ');
    escreverColuna(stdout, "Tipo", COL_TIPO);       putchar(' ');
    escreverColuna(stdout, "Coleção", COL_COLECAO); putchar(' ');
    escreverColuna(stdout, "Fav", COL_FAV);
    escreverColuna(stdout, "Modificado em", COL_DATA);
    putchar('\n');
    escreverLinhaSeparadora(stdout, '-', COL_ID + COL_NOME + COL_TIPO + COL_COLECAO + COL_FAV + COL_DATA + 3);
}

static void imprimirLinhaTabela(Catalogo *catalogo, const Arquivo *arquivo) {
    char id[16];
    char data[TAM_DATA_FORMATADA];

    snprintf(id, sizeof(id), "%d", arquivo->id);
    formatarData(arquivo->dataModificacao, data, sizeof(data));

    escreverColuna(stdout, id, COL_ID);
    escreverColuna(stdout, arquivo->nome, COL_NOME);                               putchar(' ');
    escreverColuna(stdout, arquivo->tipo, COL_TIPO);                               putchar(' ');
    escreverColuna(stdout, nomeDaColecao(catalogo, arquivo->colecaoId), COL_COLECAO); putchar(' ');
    escreverColuna(stdout, arquivo->favorito ? "*" : "", COL_FAV);
    escreverColuna(stdout, data, COL_DATA);
    putchar('\n');
}

// Recebe um VETOR de ponteiros como parâmetro e imprime a tabela.
static void imprimirTabelaArquivos(Catalogo *catalogo, Arquivo *lista[], int quantidade) {
    int i;
    imprimirCabecalhoTabela();
    for (i = 0; i < quantidade; i++) {
        imprimirLinhaTabela(catalogo, lista[i]);
    }
    printf("\n  %d arquivo(s) exibido(s). (* = favorito)\n", quantidade);
}

static void imprimirCategoriasDoArquivo(Catalogo *catalogo, const Arquivo *arquivo) {
    Categoria *categoria;
    int i;

    if (arquivo->qtdCategorias == 0) {
        printf("-");
    }
    for (i = 0; i < arquivo->qtdCategorias; i++) {
        categoria = buscarCategoriaPorId(catalogo, arquivo->categorias[i]);
        printf("%s%s [ID %d]", i > 0 ? ", " : "", categoria != NULL ? categoria->nome : "?",
               arquivo->categorias[i]);
    }
    printf("\n");
}

// Recebe o arquivo POR VALOR: só precisa ler os dados para exibir.
static void imprimirDetalhesArquivo(Catalogo *catalogo, Arquivo arquivo) {
    char criacao[TAM_DATA_FORMATADA];
    char modificacao[TAM_DATA_FORMATADA];

    formatarData(arquivo.dataCriacao, criacao, sizeof(criacao));
    formatarData(arquivo.dataModificacao, modificacao, sizeof(modificacao));

    printf("\n  ID:            %d\n", arquivo.id);
    printf("  Nome:          %s\n", arquivo.nome);
    printf("  Tipo:          %s\n", arquivo.tipo);
    printf("  Descrição:     %s\n", arquivo.descricao[0] ? arquivo.descricao : "-");
    printf("  Caminho:       %s\n", arquivo.caminho[0] ? arquivo.caminho : "-");
    printf("  Favorito:      %s\n", arquivo.favorito ? "sim" : "não");
    printf("  Coleção:       %s\n", nomeDaColecao(catalogo, arquivo.colecaoId));
    printf("  Categorias:    ");
    imprimirCategoriasDoArquivo(catalogo, &arquivo);
    printf("  Criado em:     %s\n", criacao);
    printf("  Modificado em: %s\n", modificacao);
}

static void listarColecoes(Catalogo *catalogo) {
    char data[TAM_DATA_FORMATADA];
    Colecao *colecao;
    int i;

    if (catalogo->colecoes.quantidade == 0) {
        printf("\n  Nenhuma coleção cadastrada.\n");
        return;
    }
    printf("\n");
    for (i = 0; i < catalogo->colecoes.quantidade; i++) {
        colecao = &catalogo->colecoes.itens[i];
        formatarData(colecao->dataCriacao, data, sizeof(data));
        printf("  [ID %d] %s  (%d arquivo(s), criada em %s)\n", colecao->id, colecao->nome,
               contarArquivosDaColecao(catalogo, colecao->id), data);
        if (colecao->descricao[0] != '\0') {
            printf("          %s\n", colecao->descricao);
        }
    }
}

static void listarCategorias(Catalogo *catalogo) {
    Categoria *categoria;
    int i;

    if (catalogo->categorias.quantidade == 0) {
        printf("\n  Nenhuma categoria cadastrada.\n");
        return;
    }
    printf("\n");
    for (i = 0; i < catalogo->categorias.quantidade; i++) {
        categoria = &catalogo->categorias.itens[i];
        printf("  [ID %d] %s  %s (%d arquivo(s))\n", categoria->id, categoria->nome,
               categoria->cor[0] ? categoria->cor : "(sem cor)",
               contarArquivosDaCategoria(catalogo, categoria->id));
    }
}

// Lista resumida + pede o ID. Retorna 0 se o usuário cancelar ou se não houver arquivos.
static int escolherArquivo(Catalogo *catalogo) {
    Arquivo *arquivo;
    int id, i;

    if (catalogo->arquivos.quantidade == 0) {
        printf("\n  Nenhum arquivo cadastrado.\n");
        return 0;
    }
    printf("\n");
    for (i = 0; i < catalogo->arquivos.quantidade; i++) {
        printf("  [ID %d] %s\n", catalogo->arquivos.itens[i].id, catalogo->arquivos.itens[i].nome);
    }
    id = lerInteiro("\nID do arquivo (0 = cancelar): ", 0, INT_MAX);
    if (id == 0) return 0;

    arquivo = buscarArquivoPorId(catalogo, id);
    if (arquivo == NULL) {
        printf("\n  Nenhum arquivo encontrado com o ID %d.\n", id);
        return 0;
    }
    return id;
}

// Pede a ordenação usado na listagem e na busca.
static void escolherOrdenacao(CriterioOrdenacao *criterio, int *crescente) {
    printf("\n  Ordenar por: 1 - Nome | 2 - Tipo | 3 - Data de modificação\n");
    *criterio = (CriterioOrdenacao)lerInteiro("  Critério: ", 1, 3);
    printf("  Ordem: 1 - Crescente | 2 - Decrescente\n");
    *crescente = (lerInteiro("  Ordem: ", 1, 2) == 1);
}

// Arquivos

static void telaCadastrarArquivo(Catalogo *catalogo) {
    char nome[TAM_LINHA], tipo[TAM_LINHA], descricao[TAM_LINHA], caminho[TAM_LINHA];
    DadosArquivo dados;
    Status status;
    int idCategoria, idGerado, i, repetida;

    printf("\n--- Cadastrar arquivo ---\n");
    lerLinha("Nome (obrigatório, máx. 150): ", nome, TAM_LINHA);
    lerLinha("Tipo, ex.: PDF, imagem (obrigatório, máx. 50): ", tipo, TAM_LINHA);
    lerLinha("Descrição (opcional, máx. 500): ", descricao, TAM_LINHA);
    lerLinha("Caminho/localização (opcional, máx. 400): ", caminho, TAM_LINHA);

    dados.nome = nome;
    dados.tipo = tipo;
    dados.descricao = descricao;
    dados.caminho = caminho;
    dados.favorito = lerSimNao("Marcar como favorito? (s/n): ");
    dados.colecaoId = SEM_COLECAO;
    dados.qtdCategorias = 0;

    if (catalogo->colecoes.quantidade > 0) {
        listarColecoes(catalogo);
        dados.colecaoId = lerInteiro("ID da coleção (0 = nenhuma): ", 0, INT_MAX);
    }

    if (catalogo->categorias.quantidade > 0) {
        listarCategorias(catalogo);
        while (dados.qtdCategorias < MAX_CATEGORIAS_POR_ARQUIVO) {
            idCategoria = lerInteiro("ID da categoria a vincular (0 = encerrar): ", 0, INT_MAX);
            if (idCategoria == 0) break;

            if (buscarCategoriaPorId(catalogo, idCategoria) == NULL) {
                printf("  Categoria não encontrada.\n");
                continue;
            }
            repetida = 0;
            for (i = 0; i < dados.qtdCategorias; i++) {
                if (dados.categorias[i] == idCategoria) repetida = 1;
            }
            if (repetida) {
                printf("  %s\n", mensagemStatus(ST_VINCULO_REPETIDO));
                continue;
            }
            dados.categorias[dados.qtdCategorias++] = idCategoria;
        }
    }

    status = cadastrarArquivo(catalogo, dados, &idGerado);
    if (status == ST_OK) {
        printf("\n  Arquivo cadastrado com sucesso (ID %d).\n", idGerado);
        salvarAposAlteracao(catalogo);
    } else {
        mostrarResultado(status, "");
    }
}

static void telaListarArquivos(Catalogo *catalogo) {
    FiltroBusca semFiltro;
    CriterioOrdenacao criterio;
    Arquivo **lista;
    int quantidade, crescente;

    if (catalogo->arquivos.quantidade == 0) {
        printf("\n  Nenhum arquivo cadastrado.\n");
        return;
    }
    escolherOrdenacao(&criterio, &crescente);

    limparFiltro(&semFiltro);
    lista = buscarArquivos(catalogo, &semFiltro, &quantidade);
    if (quantidade < 0) {
        printf("\n  ERRO: %s\n", mensagemStatus(ST_ERRO_MEMORIA));
        return;
    }
    ordenarArquivos(lista, quantidade, criterio, crescente);
    printf("\n  Ordenado por %s (%s):", nomeCriterio(criterio), crescente ? "crescente" : "decrescente");
    imprimirTabelaArquivos(catalogo, lista, quantidade);
    free(lista);
}

static void telaDetalhesArquivo(Catalogo *catalogo) {
    int id = escolherArquivo(catalogo);
    Arquivo *arquivo;

    if (id == 0) return;
    arquivo = buscarArquivoPorId(catalogo, id);
    imprimirDetalhesArquivo(catalogo, *arquivo); /* passa uma CÓPIA da estrutura */
}

// Lê um novo valor Enter mantém o atual e "-" apaga (campos opcionais).
static void lerNovoValor(const char rotulo[], char destino[], const char valorAtual[], int permiteApagar) {
    lerLinha(rotulo, destino, TAM_LINHA);
    if (destino[0] == '\0') {
        copiarTexto(destino, valorAtual, TAM_LINHA);
    } else if (permiteApagar && strcmp(destino, TEXTO_LIMPAR) == 0) {
        destino[0] = '\0';
    }
}

static void telaEditarArquivo(Catalogo *catalogo) {
    char nome[TAM_LINHA], tipo[TAM_LINHA], descricao[TAM_LINHA], caminho[TAM_LINHA], linha[TAM_LINHA];
    Arquivo *arquivo;
    DadosArquivo dados;
    Status status;
    int id, qtdAlteracoes;

    id = escolherArquivo(catalogo);
    if (id == 0) return;
    arquivo = buscarArquivoPorId(catalogo, id);
    imprimirDetalhesArquivo(catalogo, *arquivo);

    printf("\n  Enter mantém o valor atual. Digite '%s' para apagar um campo opcional.\n\n", TEXTO_LIMPAR);
    lerNovoValor("Novo nome: ", nome, arquivo->nome, 0);
    lerNovoValor("Novo tipo: ", tipo, arquivo->tipo, 0);
    lerNovoValor("Nova descrição: ", descricao, arquivo->descricao, 1);
    lerNovoValor("Novo caminho: ", caminho, arquivo->caminho, 1);

    dados.nome = nome;
    dados.tipo = tipo;
    dados.descricao = descricao;
    dados.caminho = caminho;
    dados.favorito = arquivo->favorito;
    dados.colecaoId = arquivo->colecaoId;
    dados.qtdCategorias = 0;

    lerLinha("Favorito? (s/n, Enter mantém): ", linha, TAM_LINHA);
    if (compararIgnorandoCaixa(linha, "s") == 0) dados.favorito = 1;
    else if (compararIgnorandoCaixa(linha, "n") == 0) dados.favorito = 0;

    if (catalogo->colecoes.quantidade > 0) {
        listarColecoes(catalogo);
        dados.colecaoId = lerInteiro("ID da nova coleção (-1 = manter, 0 = nenhuma): ", -1, INT_MAX);
        if (dados.colecaoId == -1) dados.colecaoId = arquivo->colecaoId;
    }

    status = editarArquivo(catalogo, id, dados, &qtdAlteracoes);
    if (status != ST_OK) {
        mostrarResultado(status, "");
        if (qtdAlteracoes == 0) return;
    }
    if (qtdAlteracoes == 0) {
        printf("\n  Nenhum campo foi alterado.\n");
        return;
    }
    printf("\n  Arquivo atualizado: %d campo(s) alterado(s) e registrado(s) no histórico.\n", qtdAlteracoes);
    salvarAposAlteracao(catalogo);
}

static void telaAlternarFavorito(Catalogo *catalogo) {
    int id = escolherArquivo(catalogo);
    int novoEstado;
    Status status;

    if (id == 0) return;
    status = alternarFavorito(catalogo, id, &novoEstado);
    mostrarResultado(status, novoEstado ? "Arquivo marcado como favorito." : "Arquivo desmarcado como favorito.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void telaVincularCategoria(Catalogo *catalogo) {
    int id, categoriaId;
    Status status;

    if (catalogo->categorias.quantidade == 0) {
        printf("\n  Nenhuma categoria cadastrada. Cadastre uma no menu Categorias.\n");
        return;
    }
    id = escolherArquivo(catalogo);
    if (id == 0) return;

    listarCategorias(catalogo);
    categoriaId = lerInteiro("ID da categoria (0 = cancelar): ", 0, INT_MAX);
    if (categoriaId == 0) return;

    status = vincularCategoria(catalogo, id, categoriaId);
    mostrarResultado(status, "Categoria vinculada ao arquivo.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void telaDesvincularCategoria(Catalogo *catalogo) {
    Arquivo *arquivo;
    int id, categoriaId;
    Status status;

    id = escolherArquivo(catalogo);
    if (id == 0) return;
    arquivo = buscarArquivoPorId(catalogo, id);

    if (arquivo->qtdCategorias == 0) {
        printf("\n  Este arquivo não possui categorias vinculadas.\n");
        return;
    }
    printf("\n  Categorias do arquivo: ");
    imprimirCategoriasDoArquivo(catalogo, arquivo);
    categoriaId = lerInteiro("ID da categoria a remover (0 = cancelar): ", 0, INT_MAX);
    if (categoriaId == 0) return;

    status = desvincularCategoria(catalogo, id, categoriaId);
    mostrarResultado(status, "Categoria desvinculada do arquivo.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void telaHistorico(Catalogo *catalogo) {
    HistoricoAlteracao **registros;
    char data[TAM_DATA_FORMATADA];
    int id, quantidade, i;

    id = escolherArquivo(catalogo);
    if (id == 0) return;

    registros = listarHistoricoDoArquivo(catalogo, id, &quantidade);
    if (quantidade < 0) {
        printf("\n  ERRO: %s\n", mensagemStatus(ST_ERRO_MEMORIA));
        return;
    }
    if (quantidade == 0) {
        printf("\n  Nenhum registro de histórico para este arquivo.\n");
        return;
    }

    printf("\n");
    escreverColuna(stdout, "Data", 20);
    escreverColuna(stdout, "Operação", 10);
    escreverColuna(stdout, "Campo", 12);
    escreverColuna(stdout, "Anterior", 24); putchar(' ');
    printf("Novo\n");
    escreverLinhaSeparadora(stdout, '-', 92);
    for (i = 0; i < quantidade; i++) {
        formatarData(registros[i]->dataAlteracao, data, sizeof(data));
        escreverColuna(stdout, data, 20);
        escreverColuna(stdout, nomeTipoOperacao(registros[i]->tipoOperacao), 10);
        escreverColuna(stdout, registros[i]->campoAlterado, 12);
        escreverColuna(stdout, registros[i]->valorAnterior[0] ? registros[i]->valorAnterior : "-", 24);
        putchar(' ');
        escreverColuna(stdout, registros[i]->valorNovo[0] ? registros[i]->valorNovo : "-", 24);
        putchar('\n');
    }
    free(registros);
}

static void telaExcluirArquivo(Catalogo *catalogo) {
    int id = escolherArquivo(catalogo);
    Status status;

    if (id == 0) return;
    if (!lerSimNao("Excluir o arquivo e TODO o seu histórico? (s/n): ")) {
        printf("\n  Exclusão cancelada.\n");
        return;
    }
    status = excluirArquivo(catalogo, id);
    mostrarResultado(status, "Arquivo excluído.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void menuArquivos(Catalogo *catalogo) {
    int opcao;
    do {
        exibirMenu("ARQUIVOS", OPCOES_ARQUIVOS, QTD_OPCOES(OPCOES_ARQUIVOS));
        opcao = lerInteiro("Opção: ", 0, 9);
        switch (opcao) {
            case 1: telaCadastrarArquivo(catalogo); break;
            case 2: telaListarArquivos(catalogo); break;
            case 3: telaDetalhesArquivo(catalogo); break;
            case 4: telaEditarArquivo(catalogo); break;
            case 5: telaAlternarFavorito(catalogo); break;
            case 6: telaVincularCategoria(catalogo); break;
            case 7: telaDesvincularCategoria(catalogo); break;
            case 8: telaHistorico(catalogo); break;
            case 9: telaExcluirArquivo(catalogo); break;
            default: break;
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Coleções

static void telaCadastrarColecao(Catalogo *catalogo) {
    char nome[TAM_LINHA], descricao[TAM_LINHA];
    Status status;

    printf("\n--- Cadastrar coleção ---\n");
    lerLinha("Nome (obrigatório, único, máx. 100): ", nome, TAM_LINHA);
    lerLinha("Descrição (opcional, máx. 300): ", descricao, TAM_LINHA);

    status = cadastrarColecao(catalogo, nome, descricao);
    mostrarResultado(status, "Coleção cadastrada.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void telaArquivosDaColecao(Catalogo *catalogo) {
    FiltroBusca filtro;
    Arquivo **lista;
    int quantidade;

    if (catalogo->colecoes.quantidade == 0) {
        printf("\n  Nenhuma coleção cadastrada.\n");
        return;
    }
    listarColecoes(catalogo);
    limparFiltro(&filtro);
    filtro.colecaoId = lerInteiro("ID da coleção (0 = arquivos sem coleção): ", 0, INT_MAX);
    if (filtro.colecaoId != SEM_COLECAO && buscarColecaoPorId(catalogo, filtro.colecaoId) == NULL) {
        printf("\n  %s\n", mensagemStatus(ST_COLECAO_INEXISTENTE));
        return;
    }

    lista = buscarArquivos(catalogo, &filtro, &quantidade);
    if (quantidade < 0) {
        printf("\n  ERRO: %s\n", mensagemStatus(ST_ERRO_MEMORIA));
    } else if (quantidade == 0) {
        printf("\n  Nenhum arquivo encontrado nesta coleção.\n");
    } else {
        ordenarArquivos(lista, quantidade, ORDENAR_POR_NOME, 1);
        imprimirTabelaArquivos(catalogo, lista, quantidade);
    }
    free(lista);
}

static void telaExcluirColecao(Catalogo *catalogo) {
    int id, afetados;
    Status status;

    if (catalogo->colecoes.quantidade == 0) {
        printf("\n  Nenhuma coleção cadastrada.\n");
        return;
    }
    listarColecoes(catalogo);
    id = lerInteiro("ID da coleção a excluir (0 = cancelar): ", 0, INT_MAX);
    if (id == 0) return;
    if (buscarColecaoPorId(catalogo, id) == NULL) {
        printf("\n  %s\n", mensagemStatus(ST_COLECAO_INEXISTENTE));
        return;
    }
    if (!lerSimNao("Os arquivos dela ficarão sem coleção (não serão apagados). Confirmar? (s/n): ")) {
        printf("\n  Exclusão cancelada.\n");
        return;
    }

    status = excluirColecao(catalogo, id, &afetados);
    mostrarResultado(status, "Coleção excluída.");
    if (afetados > 0) printf("  %d arquivo(s) ficaram sem coleção.\n", afetados);
    salvarAposAlteracao(catalogo);
}

static void menuColecoes(Catalogo *catalogo) {
    int opcao;
    do {
        exibirMenu("COLEÇÕES", OPCOES_COLECOES, QTD_OPCOES(OPCOES_COLECOES));
        opcao = lerInteiro("Opção: ", 0, 4);
        switch (opcao) {
            case 1: telaCadastrarColecao(catalogo); break;
            case 2: listarColecoes(catalogo); break;
            case 3: telaArquivosDaColecao(catalogo); break;
            case 4: telaExcluirColecao(catalogo); break;
            default: break;
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Categorias

static void telaCadastrarCategoria(Catalogo *catalogo) {
    char nome[TAM_LINHA], cor[TAM_LINHA];
    Status status;

    printf("\n--- Cadastrar categoria ---\n");
    lerLinha("Nome (obrigatório, único, máx. 60): ", nome, TAM_LINHA);
    lerLinha("Cor em hexadecimal, ex.: #EF4444 (opcional): ", cor, TAM_LINHA);

    status = cadastrarCategoria(catalogo, nome, cor);
    mostrarResultado(status, "Categoria cadastrada.");
    if (status == ST_OK) salvarAposAlteracao(catalogo);
}

static void telaExcluirCategoria(Catalogo *catalogo) {
    int id, afetados;
    Status status;

    if (catalogo->categorias.quantidade == 0) {
        printf("\n  Nenhuma categoria cadastrada.\n");
        return;
    }
    listarCategorias(catalogo);
    id = lerInteiro("ID da categoria a excluir (0 = cancelar): ", 0, INT_MAX);
    if (id == 0) return;
    if (buscarCategoriaPorId(catalogo, id) == NULL) {
        printf("\n  %s\n", mensagemStatus(ST_CATEGORIA_INEXISTENTE));
        return;
    }
    if (!lerSimNao("Ela será removida de todos os arquivos. Confirmar? (s/n): ")) {
        printf("\n  Exclusão cancelada.\n");
        return;
    }

    status = excluirCategoria(catalogo, id, &afetados);
    mostrarResultado(status, "Categoria excluída.");
    if (afetados > 0) printf("  Removida de %d arquivo(s).\n", afetados);
    salvarAposAlteracao(catalogo);
}

static void menuCategorias(Catalogo *catalogo) {
    int opcao;
    do {
        exibirMenu("CATEGORIAS", OPCOES_CATEGORIAS, QTD_OPCOES(OPCOES_CATEGORIAS));
        opcao = lerInteiro("Opção: ", 0, 3);
        switch (opcao) {
            case 1: telaCadastrarCategoria(catalogo); break;
            case 2: listarCategorias(catalogo); break;
            case 3: telaExcluirCategoria(catalogo); break;
            default: break;
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Busca combinada

static void telaBuscaCombinada(Catalogo *catalogo) {
    FiltroBusca filtro;
    CriterioOrdenacao criterio;
    char linha[TAM_LINHA];
    Arquivo **resultado;
    int quantidade, crescente;

    if (catalogo->arquivos.quantidade == 0) {
        printf("\n  Nenhum arquivo cadastrado.\n");
        return;
    }

    printf("\n--- Busca combinada --- (Enter = não filtrar pelo critério)\n");
    limparFiltro(&filtro);

    lerLinha("Texto no nome ou na descrição: ", linha, TAM_LINHA);
    copiarTexto(filtro.texto, linha, sizeof(filtro.texto));

    lerLinha("Tipo exato (ex.: PDF): ", linha, TAM_LINHA);
    copiarTexto(filtro.tipo, linha, sizeof(filtro.tipo));

    if (catalogo->colecoes.quantidade > 0) {
        listarColecoes(catalogo);
        filtro.colecaoId = lerInteiro("Coleção (-1 = qualquer, 0 = sem coleção, ou o ID): ", -1, INT_MAX);
    }
    if (catalogo->categorias.quantidade > 0) {
        listarCategorias(catalogo);
        filtro.categoriaId = lerInteiro("Categoria (0 = qualquer, ou o ID): ", 0, INT_MAX);
    }
    filtro.somenteFavoritos = lerSimNao("Somente favoritos? (s/n): ");

    escolherOrdenacao(&criterio, &crescente);

    resultado = buscarArquivos(catalogo, &filtro, &quantidade);
    if (quantidade < 0) {
        printf("\n  ERRO: %s\n", mensagemStatus(ST_ERRO_MEMORIA));
        return;
    }
    if (quantidade == 0) {
        printf("\n  A busca não encontrou nenhum arquivo com esses critérios.\n");
        return;
    }
    ordenarArquivos(resultado, quantidade, criterio, crescente);
    imprimirTabelaArquivos(catalogo, resultado, quantidade);
    free(resultado);
}

// Relatórios

static void telaMatriz(Catalogo *catalogo) {
    int **matriz; /* matriz alocada dinamicamente vetor de ponteiros para linhas */
    int linhas, colunas;

    if (catalogo->arquivos.quantidade == 0) {
        printf("\n  Nenhum arquivo cadastrado.\n");
        return;
    }
    matriz = criarMatrizColecaoCategoria(catalogo, &linhas, &colunas);
    if (matriz == NULL) {
        printf("\n  ERRO: %s\n", mensagemStatus(ST_ERRO_MEMORIA));
        return;
    }
    printf("\nQuantidade de arquivos por coleção (linhas) e categoria (colunas):\n\n");
    escreverMatrizColecaoCategoria(stdout, catalogo, matriz, linhas, colunas);
    liberarMatriz(matriz, linhas);
}

static void menuRelatorios(Catalogo *catalogo) {
    int opcao;
    do {
        exibirMenu("RELATÓRIOS", OPCOES_RELATORIOS, QTD_OPCOES(OPCOES_RELATORIOS));
        opcao = lerInteiro("Opção: ", 0, 2);
        switch (opcao) {
            case 1:
                telaMatriz(catalogo);
                break;
            case 2:
                if (exportarRelatorio(catalogo, ARQ_RELATORIO)) {
                    printf("\n  Relatório exportado para '%s'.\n", ARQ_RELATORIO);
                }
                break;
            default:
                break;
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Menu principal

void executarMenuPrincipal(Catalogo *catalogo) {
    int opcao;
    do {
        exibirMenu("ARQUIVINDEX - Catálogo de acervos digitais", OPCOES_PRINCIPAL,
                   QTD_OPCOES(OPCOES_PRINCIPAL));
        opcao = lerInteiro("Opção: ", 0, 5);
        switch (opcao) {
            case 1: menuArquivos(catalogo); break;
            case 2: menuColecoes(catalogo); break;
            case 3: menuCategorias(catalogo); break;
            case 4: telaBuscaCombinada(catalogo); pausar(); break;
            case 5: menuRelatorios(catalogo); break;
            default: break;
        }
    } while (opcao != 0);
}
