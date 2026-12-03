/*
 * Interface com o usuário no terminal.
 * Lê as opções, chama as funções do catálogo/consulta e mostra o
 * resultado ou a mensagem de erro.
 */
#ifndef MENU_H
#define MENU_H

#include "catalogo.h"

#define TAM_OPCAO 48

/* Mostra um título e a lista de opções. 'opcoes' é uma matriz de
 * caracteres: cada linha é o texto de uma opção. */
void exibirMenu(const char titulo[], const char opcoes[][TAM_OPCAO], int qtdOpcoes);

// Laço principal do programa; retorna quando o usuário escolhe Sair.
void executarMenuPrincipal(Catalogo *catalogo);

#endif
