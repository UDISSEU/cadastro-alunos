/* Integrantes: [NOME DO INTEGRANTE 1], [NOME DO INTEGRANTE 2] */

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int codigo;
    char titulo[100];
    char disciplina[50];
    int prioridade;
    float valor;
    int concluida;
} Tarefa;

enum ResultadoLeitura {
    LEITURA_LINHA_LONGA = -1,
    LEITURA_TEXTO_VAZIO = -2,
    LEITURA_EOF = 0,
    LEITURA_OK = 1
};

/* Le uma linha, remove o \n e descarta o restante se ela for longa demais. */
static int ler_linha(char texto[], size_t tamanho) {
    size_t comprimento;
    int caractere;

    if (fgets(texto, (int)tamanho, stdin) == NULL) {
        return LEITURA_EOF;
    }

    comprimento = strlen(texto);
    if (comprimento > 0 && texto[comprimento - 1] == '\n') {
        texto[comprimento - 1] = '\0';
        return LEITURA_OK;
    }

    caractere = getchar();
    if (caractere == '\n' || caractere == EOF) {
        return LEITURA_OK;
    }

    while (caractere != '\n' && caractere != EOF) {
        caractere = getchar();
    }
    return LEITURA_LINHA_LONGA;
}

/* Retorna LEITURA_OK, LEITURA_EOF, LEITURA_LINHA_LONGA ou LEITURA_TEXTO_VAZIO. */
static int ler_texto(char texto[], size_t tamanho) {
    size_t i;
    int resultado = ler_linha(texto, tamanho);

    if (resultado != LEITURA_OK) {
        return resultado;
    }

    for (i = 0; texto[i] != '\0'; i++) {
        if (!isspace((unsigned char)texto[i])) {
            return LEITURA_OK;
        }
    }

    return LEITURA_TEXTO_VAZIO;
}

/* Converte texto em inteiro somente quando toda a linha e valida. */
static int converter_inteiro(const char texto[], long minimo, long maximo,
                             long *resultado) {
    char *fim;
    long valor;

    errno = 0;
    valor = strtol(texto, &fim, 10);
    if (texto[0] == '\0' || fim == texto || *fim != '\0' ||
        errno == ERANGE || valor < minimo || valor > maximo) {
        return 0;
    }

    *resultado = valor;
    return 1;
}

/* Converte texto em float finito, sem sobras e dentro do intervalo pedido. */
static int converter_float(const char texto[], float minimo, float maximo,
                           float *resultado) {
    char *fim;
    float valor;

    errno = 0;
    valor = strtof(texto, &fim);
    if (texto[0] == '\0' || fim == texto || *fim != '\0' ||
        errno == ERANGE || !isfinite(valor) || valor < minimo ||
        valor > maximo) {
        return 0;
    }

    *resultado = valor;
    return 1;
}

enum ResultadoCadastro {
    CADASTRO_FIM = 0,
    CADASTRO_CANCELADO = 1,
    CADASTRO_CONCLUIDO = 2
};

/* Repete a leitura de texto ate receber um valor valido ou EOF. */
static int ler_texto_obrigatorio(const char prompt[], char texto[],
                                 size_t tamanho) {
    int leitura;

    while (1) {
        printf("%s", prompt);
        leitura = ler_texto(texto, tamanho);

        if (leitura == LEITURA_OK) {
            return 1;
        }
        if (leitura == LEITURA_EOF) {
            return 0;
        }
        if (leitura == LEITURA_LINHA_LONGA) {
            printf("Linha longa demais. Tente novamente.\n");
        } else {
            printf("O texto nao pode ficar vazio ou conter apenas espacos.\n");
        }
    }
}

/* Le um inteiro dentro do intervalo informado, repetindo entradas invalidas. */
static int ler_inteiro_obrigatorio(const char prompt[], long minimo,
                                   long maximo, long *resultado) {
    char linha[128];
    int leitura;

    while (1) {
        printf("%s", prompt);
        leitura = ler_linha(linha, sizeof(linha));

        if (leitura == LEITURA_EOF) {
            return 0;
        }
        if (leitura == LEITURA_LINHA_LONGA ||
            !converter_inteiro(linha, minimo, maximo, resultado)) {
            printf("Numero invalido. Tente novamente.\n");
            continue;
        }

        return 1;
    }
}

/* Le um float nao negativo, aceitando o ponto como separador decimal. */
static int ler_valor_obrigatorio(float *resultado) {
    char linha[128];
    int leitura;

    while (1) {
        printf("Valor (use ponto para decimais): ");
        leitura = ler_linha(linha, sizeof(linha));

        if (leitura == LEITURA_EOF) {
            return 0;
        }
        if (leitura == LEITURA_LINHA_LONGA ||
            !converter_float(linha, 0.0f, FLT_MAX, resultado)) {
            printf("Valor invalido. Digite um numero nao negativo.\n");
            continue;
        }

        return 1;
    }
}

/* Aumenta o vetor se preciso e so grava a tarefa depois de todos os dados. */
static int cadastrar_tarefa(Tarefa **tarefas, size_t *quantidade,
                            size_t *capacidade,
                            unsigned long *proximo_codigo) {
    Tarefa nova_tarefa;
    Tarefa *temporario;
    size_t nova_capacidade;
    long prioridade;

    if (*proximo_codigo > (unsigned long)INT_MAX) {
        printf("Limite de codigos atingido. Cadastro cancelado.\n");
        return CADASTRO_CANCELADO;
    }

    if (*quantidade == *capacidade) {
        if (*capacidade > ((size_t)-1) / 2 / sizeof(**tarefas)) {
            printf("Nao ha espaco para aumentar o vetor. Cadastro cancelado.\n");
            return CADASTRO_CANCELADO;
        }

        nova_capacidade = *capacidade * 2;
        temporario = realloc(*tarefas, nova_capacidade * sizeof(**tarefas));
        if (temporario == NULL) {
            printf("Nao foi possivel aumentar o espaco. Cadastro cancelado.\n");
            return CADASTRO_CANCELADO;
        }

        *tarefas = temporario;
        *capacidade = nova_capacidade;
    }

    if (!ler_texto_obrigatorio("Titulo: ", nova_tarefa.titulo,
                               sizeof(nova_tarefa.titulo))) {
        return CADASTRO_FIM;
    }
    if (!ler_texto_obrigatorio("Disciplina: ", nova_tarefa.disciplina,
                               sizeof(nova_tarefa.disciplina))) {
        return CADASTRO_FIM;
    }
    if (!ler_inteiro_obrigatorio("Prioridade (1 a 3): ", 1, 3,
                                 &prioridade)) {
        return CADASTRO_FIM;
    }
    if (!ler_valor_obrigatorio(&nova_tarefa.valor)) {
        return CADASTRO_FIM;
    }

    nova_tarefa.codigo = (int)*proximo_codigo;
    nova_tarefa.prioridade = (int)prioridade;
    nova_tarefa.concluida = 0;
    (*tarefas)[*quantidade] = nova_tarefa;
    (*quantidade)++;
    (*proximo_codigo)++;

    printf("Tarefa cadastrada com codigo %d.\n", nova_tarefa.codigo);
    return CADASTRO_CONCLUIDO;
}

/* Exibe todos os campos de uma unica tarefa. */
static void exibir_tarefa(const Tarefa *tarefa) {
    const char *situacao = tarefa->concluida ? "Concluída" : "Pendente";

    printf("\nCodigo: %d\n", tarefa->codigo);
    printf("Titulo: %s\n", tarefa->titulo);
    printf("Disciplina: %s\n", tarefa->disciplina);
    printf("Prioridade: %d\n", tarefa->prioridade);
    printf("Valor: %.2f\n", tarefa->valor);
    printf("Situacao: %s\n", situacao);
}

/* Lista somente os registros cadastrados, de zero ate quantidade - 1. */
static void listar_tarefas(const Tarefa tarefas[], size_t quantidade) {
    size_t i;

    if (quantidade == 0) {
        printf("Ainda nao ha tarefas cadastradas.\n");
        return;
    }

    for (i = 0; i < quantidade; i++) {
        exibir_tarefa(&tarefas[i]);
    }
}

/* Procura pelo codigo e devolve sua posicao, ou -1 se nao existir. */
static int encontrar_indice_por_codigo(const Tarefa tarefas[],
                                       size_t quantidade, int codigo) {
    size_t i;

    for (i = 0; i < quantidade; i++) {
        if (tarefas[i].codigo == codigo) {
            return (int)i;
        }
    }

    return -1;
}

/* Pede um codigo e exibe a tarefa encontrada; retorna 0 em caso de EOF. */
static int buscar_tarefa(const Tarefa tarefas[], size_t quantidade) {
    long codigo;
    int indice;

    if (quantidade == 0) {
        printf("Ainda nao ha tarefas cadastradas.\n");
        return 1;
    }

    if (!ler_inteiro_obrigatorio("Codigo da tarefa: ", 1, INT_MAX,
                                 &codigo)) {
        return 0;
    }

    indice = encontrar_indice_por_codigo(tarefas, quantidade, (int)codigo);
    if (indice == -1) {
        printf("Nao foi encontrada tarefa com esse codigo.\n");
    } else {
        exibir_tarefa(&tarefas[indice]);
    }

    return 1;
}

/* Edita um unico campo; retorna 0 se a leitura terminar por EOF. */
static int editar_tarefa(Tarefa tarefas[], size_t quantidade) {
    long codigo;
    long opcao;
    long nova_prioridade;
    long nova_situacao;
    int indice;
    float novo_valor;
    char novo_titulo[100];
    char nova_disciplina[50];
    Tarefa *tarefa;

    if (quantidade == 0) {
        printf("Ainda nao ha tarefas cadastradas.\n");
        return 1;
    }

    if (!ler_inteiro_obrigatorio("Codigo da tarefa: ", 1, INT_MAX,
                                 &codigo)) {
        return 0;
    }

    indice = encontrar_indice_por_codigo(tarefas, quantidade, (int)codigo);
    if (indice == -1) {
        printf("Nao foi encontrada tarefa com esse codigo.\n");
        return 1;
    }

    tarefa = &tarefas[indice];
    exibir_tarefa(tarefa);
    printf("\n1 - Alterar titulo\n");
    printf("2 - Alterar disciplina\n");
    printf("3 - Alterar prioridade\n");
    printf("4 - Alterar valor\n");
    printf("5 - Alterar situacao\n");
    printf("0 - Cancelar\n");

    if (!ler_inteiro_obrigatorio("Escolha um campo: ", 0, 5, &opcao)) {
        return 0;
    }

    switch (opcao) {
        case 1:
            if (!ler_texto_obrigatorio("Novo titulo: ", novo_titulo,
                                       sizeof(novo_titulo))) {
                return 0;
            }
            strcpy(tarefa->titulo, novo_titulo);
            break;
        case 2:
            if (!ler_texto_obrigatorio("Nova disciplina: ", nova_disciplina,
                                       sizeof(nova_disciplina))) {
                return 0;
            }
            strcpy(tarefa->disciplina, nova_disciplina);
            break;
        case 3:
            if (!ler_inteiro_obrigatorio("Nova prioridade (1 a 3): ", 1, 3,
                                         &nova_prioridade)) {
                return 0;
            }
            tarefa->prioridade = (int)nova_prioridade;
            break;
        case 4:
            if (!ler_valor_obrigatorio(&novo_valor)) {
                return 0;
            }
            tarefa->valor = novo_valor;
            break;
        case 5:
            printf("0 - Pendente\n");
            printf("1 - Concluida\n");
            if (!ler_inteiro_obrigatorio("Nova situacao: ", 0, 1,
                                         &nova_situacao)) {
                return 0;
            }
            tarefa->concluida = (int)nova_situacao;
            break;
        case 0:
            printf("Edicao cancelada.\n");
            return 1;
        default:
            /* O helper limita a opcao a 0..5. */
            return 1;
    }

    printf("Tarefa atualizada.\n");
    exibir_tarefa(tarefa);
    return 1;
}

/* Remove a tarefa confirmada e fecha o espaco deslocando os registros. */
static int remover_tarefa(Tarefa tarefas[], size_t *quantidade) {
    long codigo;
    long confirmacao;
    int indice;
    size_t i;

    if (*quantidade == 0) {
        printf("Ainda nao ha tarefas cadastradas.\n");
        return 1;
    }

    if (!ler_inteiro_obrigatorio("Codigo da tarefa: ", 1, INT_MAX,
                                 &codigo)) {
        return 0;
    }

    indice = encontrar_indice_por_codigo(tarefas, *quantidade, (int)codigo);
    if (indice == -1) {
        printf("Nao foi encontrada tarefa com esse codigo.\n");
        return 1;
    }

    exibir_tarefa(&tarefas[indice]);
    if (!ler_inteiro_obrigatorio("Confirmar remocao? (1 sim, 0 nao): ",
                                 0, 1, &confirmacao)) {
        return 0;
    }

    if (confirmacao == 0) {
        printf("Remocao cancelada.\n");
        return 1;
    }

    for (i = (size_t)indice; i < *quantidade - 1; i++) {
        tarefas[i] = tarefas[i + 1];
    }
    (*quantidade)--;

    printf("Tarefa removida.\n");
    return 1;
}

int main(void) {
    char linha[128];
    long opcao;
    int leitura;
    int fim_programa = 0;
    size_t quantidade = 0;
    size_t capacidade = 2;
    unsigned long proximo_codigo = 1;
    Tarefa *tarefas = malloc(capacidade * sizeof(*tarefas));

    if (tarefas == NULL) {
        printf("Nao foi possivel reservar memoria para as tarefas.\n");
        return 1;
    }

    do {
        printf("\n=== Gerenciador de Tarefas e Trabalhos ===\n");
        printf("1 - Cadastrar tarefa\n");
        printf("2 - Listar tarefas\n");
        printf("3 - Buscar tarefa por codigo\n");
        printf("4 - Editar tarefa\n");
        printf("5 - Remover tarefa\n");
        printf("0 - Sair\n");
        printf("Escolha uma opcao: ");

        leitura = ler_linha(linha, sizeof(linha));
        if (leitura == LEITURA_EOF) {
            printf("Fim da entrada. Encerrando o programa.\n");
            break;
        }

        if (leitura == LEITURA_LINHA_LONGA) {
            printf("Linha longa demais. Digite uma opcao de 0 a 5.\n");
            continue;
        }

        if (!converter_inteiro(linha, 0, 5, &opcao)) {
            printf("Entrada invalida. Digite um numero inteiro de 0 a 5.\n");
            continue;
        }

        switch (opcao) {
            case 1:
                if (cadastrar_tarefa(&tarefas, &quantidade, &capacidade,
                                     &proximo_codigo) == CADASTRO_FIM) {
                    printf("Fim da entrada. Cadastro incompleto descartado.\n");
                    fim_programa = 1;
                }
                break;
            case 2:
                listar_tarefas(tarefas, quantidade);
                break;
            case 3:
                if (!buscar_tarefa(tarefas, quantidade)) {
                    printf("Fim da entrada. Encerrando o programa.\n");
                    fim_programa = 1;
                }
                break;
            case 4:
                if (!editar_tarefa(tarefas, quantidade)) {
                    printf("Fim da entrada. Encerrando o programa.\n");
                    fim_programa = 1;
                }
                break;
            case 5:
                if (!remover_tarefa(tarefas, &quantidade)) {
                    printf("Fim da entrada. Encerrando o programa.\n");
                    fim_programa = 1;
                }
                break;
            case 0:
                printf("Encerrando o programa.\n");
                break;
            default:
                printf("Opcao invalida. Escolha um numero de 0 a 5.\n");
                break;
        }
    } while (opcao != 0 && !fim_programa);

    free(tarefas);
    return 0;
}
