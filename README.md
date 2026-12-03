# ArquivIndex

Sistema de catalogação de acervos digitais no terminal. O usuário cadastra os
**metadados** dos seus arquivos (nome, tipo, descrição, caminho), organiza-os em
**coleções**, classifica-os com **categorias** e o sistema registra
automaticamente o **histórico** de cada alteração. Os dados ficam salvos em
arquivos binários (`.dat`) e podem ser exportados para um relatório `.txt`.

**Problema resolvido:** acervos digitais pessoais ou de pequenos escritórios
acumulam arquivos sem nenhum registro estruturado, o que dificulta
localizá-los, classificá-los e saber o que mudou em cada um.

Desenvolvido por **Davi Tirapeli Vieira** e **Nuno Reis**

## Como compilar e executar

Os arquivos-fonte ficam em `src/`, os cabeçalhos em `include/` e os dados
gravados pelo programa na pasta `data/`.

- No Linux/macOS

```bash
gcc -std=c99 -Wall -Wextra -I include -o arquivindex src/*.c
./arquivindex           
```

- No Windows (PowerShell):

```powershell
gcc -std=c99 -Wall -Wextra -I include -o arquivindex.exe (Get-ChildItem src\*.c).FullName
.\arquivindex.exe
```

A opção `-I include` indica ao compilador onde procurar os arquivos `.h`.
Execute sempre a partir da raiz do projeto, para que a pasta `data/` seja
encontrada.

No **Code::Blocks**: crie um projeto *Console application* em C, adicione os
arquivos de `src/` e `include/` e, em *Project → Build options → Search
directories → Compiler*, adicione a pasta `include`.

> **Acentos no Windows:** o programa já configura o console para UTF-8
> (`SetConsoleOutputCP`). Se ainda aparecerem caracteres estranhos, salve os
> arquivos-fonte em UTF-8 ou rode `chcp 65001` antes de executar.

## Funcionalidades

| Menu | O que faz |
|---|---|
| **Arquivos** | cadastrar, listar com ordenação, ver detalhes, editar, marcar/desmarcar favorito, vincular e desvincular categoria, ver histórico, excluir |
| **Coleções** | cadastrar, listar, listar os arquivos de uma coleção, excluir |
| **Categorias** | cadastrar (com cor `#RRGGBB`), listar, excluir |
| **Busca combinada** | filtra ao mesmo tempo por texto (nome/descrição), tipo, coleção, categoria e favoritos; depois ordena |
| **Relatórios** | matriz coleção × categoria na tela; exportação do relatório completo para `relatorio_arquivindex.txt` |

**Ordenação:** por nome, tipo ou data de modificação, crescente ou decrescente.

**Histórico automático:** ao cadastrar grava um registro de CRIAÇÃO; ao editar,
grava **um registro por campo alterado**, com valor anterior e valor novo.

**Regras de integridade:**

| Ação | Comportamento |
|---|---|
| Excluir uma coleção | os arquivos continuam existindo, ficam sem coleção (e isso vai para o histórico) |
| Excluir uma categoria | ela é removida de todos os arquivos |
| Excluir um arquivo | o histórico dele é apagado junto |
| Vincular a mesma categoria duas vezes | rejeitado |

## Arquitetura de pastas

```
ArquivIndex_C/
├── data/      arquivos .dat gerados pelo programa
├── include/   cabeçalhos (.h)
├── src/       código-fonte (.c), incluindo main.c
├── Makefile
└── README.md
```

## Estrutura do projeto

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | aloca o catálogo, carrega os dados, abre o menu, salva e libera a memória ao sair |
| `catalogo.h` / `catalogo.c` | estruturas (Coleção, Categoria, Arquivo, Histórico) e todas as regras de negócio e validações |
| `consulta.h` / `consulta.c` | busca combinada, ordenação e matriz do relatório (só lê os dados) |
| `persistencia.h` / `persistencia.c` | gravação/leitura dos `.dat` e exportação do relatório `.txt` |
| `menu.h` / `menu.c` | telas do terminal: lê as opções e mostra resultados e mensagens de erro |
| `utilitarios.h` / `utilitarios.c` | leitura validada do teclado e funções de texto |
| `data.h` / `data.c` | estrutura `Data` e funções de data/hora |

Os módulos seguem a seguinte separação no projeto: `catalogo` faz o papel de
model + controller (nunca imprime nada; devolve um `Status`), e `menu` faz o
papel da view (traduz o `Status` em mensagem com `mensagemStatus()`).

## Onde cada conceito exigido aparece

| Conceito | Onde está no código |
|---|---|
| **Entrada e saída** | `lerLinha`, `lerInteiro`, `lerSimNao` (fgets/strtol) em `utilitarios.c`; `printf` em `menu.c` |
| **Estruturas de controle** | `do-while` + `switch` em todos os menus (`menu.c`); laços `for`/`while` na busca e na ordenação (`consulta.c`) |
| **Ponteiros (variáveis, não parâmetros)** | `Catalogo *catalogo` em `main`; `Arquivo *arquivo` em `editarArquivo`; `Arquivo *atual` em `ordenarArquivos`; `int **matriz` em `telaMatriz`; `char *quebra` em `lerLinha` |
| **Alocação dinâmica** | `malloc` do catálogo (`main.c`); vetores que crescem com `realloc` (`garantirCapacidade` em `catalogo.c`); `malloc` do resultado da busca (`buscarArquivos`); matriz com `malloc` + `calloc` (`criarMatrizColecaoCategoria`) |
| **Desalocação** | `liberarCatalogo` + `free(catalogo)` em `main.c`; `free(lista)` após cada busca; `liberarMatriz` |
| **Vetores/matrizes como parâmetro** | `exibirMenu(titulo, const char opcoes[][TAM_OPCAO], ...)` recebe **matriz**; `ordenarArquivos(Arquivo *vetor[], ...)` e `imprimirTabelaArquivos(..., Arquivo *lista[], ...)` recebem **vetor**; `liberarMatriz(int **matriz, ...)` |
| **Vetores, strings e matrizes** | `int categorias[20]` dentro de `Arquivo`; strings `char nome[151]` etc.; matrizes `OPCOES_*` dos menus e a matriz coleção × categoria |
| **Variável do tipo estrutura** | `FiltroBusca filtro`, `DadosArquivo dados`, `CabecalhoDados cabecalho` |
| **Vetor de estruturas** | `Arquivo *itens`, `Colecao *itens`... dentro das listas do catálogo |
| **Aninhamento de estruturas** | `Data` dentro de `Arquivo`, `Colecao` e `HistoricoAlteracao`; as quatro `Lista*` dentro de `Catalogo` |
| **Estrutura por valor** | `compararDatas(Data a, Data b)`, `formatarData(Data d, ...)`, `cadastrarArquivo(..., DadosArquivo dados, ...)`, `imprimirDetalhesArquivo(..., Arquivo arquivo)` |
| **Estrutura por referência** | praticamente todas as funções recebem `Catalogo *catalogo`; `limparFiltro(FiltroBusca *filtro)` |
| **Arquivos** | `fopen`/`fwrite`/`fread`/`fclose` em modo binário (`gravarVetor`, `lerVetor`); `fprintf` em modo texto (`exportarRelatorio`) |
| **Divisão em arquivos** | `main.c` + 6 pares `.h`/`.c` com *include guards* (`#ifndef ... #define ... #endif`) |

## Validações e mensagens de erro

- Campos obrigatórios em branco (nome, tipo) e textos acima do limite
- Nome de coleção ou categoria repetido (sem diferenciar maiúsculas)
- Cor de categoria fora do formato `#RRGGBB`
- Coleção, categoria ou arquivo inexistente (ID inválido)
- Categoria repetida no mesmo arquivo, desvincular categoria que não está vinculada
- Letras ou números fora do intervalo nos menus
- Pasta `data/` inexistente: o programa avisa que não conseguiu criar os arquivos e pede para verificar a pasta
- Busca sem resultados: "A busca não encontrou nenhum arquivo com esses critérios."
- Falha ao alocar memória (todas as chamadas de `malloc`/`realloc`/`calloc` são verificadas)
- Falha ao abrir, criar, ler ou gravar arquivos; arquivo `.dat` corrompido (verificado por um cabeçalho com assinatura e versão). Nesse caso o programa pergunta antes de sobrescrever.
- Exclusões pedem confirmação

## Arquivos gerados

| Arquivo | Conteúdo |
|---|---|
| `data/colecoes.dat`, `data/categorias.dat`, `data/arquivos.dat`, `data/historico.dat` | dados do catálogo (binário). São salvos a cada alteração e ao sair. |
| `relatorio_arquivindex.txt` | relatório legível gerado pelo menu Relatórios |

Para começar do zero, basta apagar os arquivos `.dat` da pasta `data/` (mantendo a pasta).