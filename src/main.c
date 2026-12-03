/*
 * ArquivIndex - sistema de catalogação de acervos digitais.
 *
 * O usuário cadastra os metadados dos seus arquivos, organiza-os em
 * coleções, classifica-os com categorias e o sistema registra
 * automaticamente o histórico de cada alteração. Os dados ficam salvos
 * em arquivos binários (.dat) na mesma pasta do programa.
 */
#include <stdio.h>
#include <stdlib.h>
#include "catalogo.h"
#include "persistencia.h"
#include "menu.h"
#include "utilitarios.h"

int main(void) {
    Catalogo *catalogo; /* o catálogo inteiro vive na memória dinâmica */
    ResultadoCarga carga;

    configurarConsole();

    catalogo = malloc(sizeof(Catalogo));
    if (catalogo == NULL) {
        printf("ERRO: não foi possível alocar memória para o catálogo.\n");
        return EXIT_FAILURE;
    }
    inicializarCatalogo(catalogo);

    carga = carregarCatalogo(catalogo);
    if (carga == CARGA_PRIMEIRO_USO) {
        printf("Nenhum dado salvo encontrado. Iniciando um catálogo vazio.\n");
    } else if (carga == CARGA_ERRO) {
        printf("\nNão foi possível carregar os dados salvos.\n");
        if (!lerSimNao("Iniciar com o catálogo vazio? Os arquivos .dat atuais serão "
                       "sobrescritos na próxima gravação. (s/n): ")) {
            printf("Programa encerrado sem alterar os dados.\n");
            liberarCatalogo(catalogo);
            free(catalogo);
            return EXIT_FAILURE;
        }
        liberarCatalogo(catalogo); /* descarta o que foi carregado pela metade */
    } else {
        printf("Dados carregados: %d arquivo(s), %d coleção(ões), %d categoria(s).\n",
               catalogo->arquivos.quantidade, catalogo->colecoes.quantidade,
               catalogo->categorias.quantidade);
    }

    executarMenuPrincipal(catalogo);

    if (salvarCatalogo(catalogo)) {
        printf("\nDados salvos. Até logo!\n");
    } else {
        printf("\nATENÇÃO: houve erro ao salvar os dados antes de sair.\n");
    }

    liberarCatalogo(catalogo);
    free(catalogo);
    return EXIT_SUCCESS;
}
