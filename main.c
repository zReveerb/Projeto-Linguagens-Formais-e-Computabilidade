// Criado por Heitor em 19/09/2025 e completado por Gemini.
// Este programa simula o funcionamento de autômatos de pilha em C.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h" // Biblioteca para manipulação de JSON

// --- Estruturas de Dados --- //

// Estrutura para a pilha do autômato
typedef struct Pilha {
    char info;
    struct Pilha *prox;
} Pilha;

struct Estados; // Declaração antecipada da struct Estados

// Estrutura para as transições do autômato
typedef struct Transicao {
    char leitura;        // Símbolo a ser lido da fita ('\0' para epsilon)
    char topo_pilha;     // Símbolo esperado no topo da pilha ('\0' para qualquer topo)
    char *substituir_topo; // String para empilhar ('\0' para pop)
    struct Estados *destino;
    struct Transicao *prox;
} Transicao;

// Estrutura para os estados do autômato
typedef struct Estados {
    char *nome;
    int eh_final; // 1 se for final, 0 caso contrário
    Transicao *transicoes;
    struct Estados *prox;
} Estados;

// Estrutura que representa o autômato completo
typedef struct Automato {
    Estados *estados;
    Estados *estado_inicial;
    char *alfabeto_entrada;
    char *alfabeto_pilha;
} Automato;

// --- Funções Auxiliares de Pilha --- //

// Cria (inicializa) uma pilha vazia
void criaPilha(Pilha **p) {
    *p = NULL;
}

// Verifica se a pilha está vazia
int ehVazia(Pilha *p) {
    return p == NULL;
}

// Empilha um único caractere
int push(Pilha **p, char elem) {
    Pilha *novo = (Pilha *)malloc(sizeof(Pilha));
    if (!novo) {
        printf("Erro de alocacao de memoria para a pilha.\n");
        return 0;
    }
    novo->info = elem;
    novo->prox = *p;
    *p = novo;
    return 1;
}

// Desempilha um caractere
char pop(Pilha **p) {
    if (ehVazia(*p)) {
        return '\0';
    }
    Pilha *temp = *p;
    char info = temp->info;
    *p = (*p)->prox;
    free(temp);
    return info;
}

// Empilha uma string (na ordem inversa para manter a sequência)
void pushString(Pilha **p, const char *str) {
    if (str == NULL) return;
    int len = strlen(str);
    for (int i = len - 1; i >= 0; i--) {
        push(p, str[i]);
    }
}

// Clona o estado atual da pilha para um novo ramo de simulação
Pilha* clonarPilha(Pilha *original) {
    if (original == NULL) {
        return NULL;
    }
    Pilha *novaPilha = (Pilha*)malloc(sizeof(Pilha));
    novaPilha->info = original->info;
    novaPilha->prox = clonarPilha(original->prox);
    return novaPilha;
}

// Libera a memória de uma pilha
void liberarPilha(Pilha *p) {
    Pilha *atual = p;
    while (atual != NULL) {
        Pilha *temp = atual;
        atual = atual->prox;
        free(temp);
    }
}

// Imprime o conteúdo da pilha (para visualização do processamento)
void imprimePilha(Pilha *p) {
    if (ehVazia(p)) {
        printf("[]");
        return;
    }
    printf("[");
    Pilha *temp = p;
    while (temp != NULL) {
        printf("%c", temp->info);
        if (temp->prox != NULL) printf(", ");
        temp = temp->prox;
    }
    printf("]");
}

// --- Funções do Autômato --- //

// Encontra um estado pelo nome
Estados* encontrarEstado(Automato *ap, const char *nome) {
    Estados *atual = ap->estados;
    while (atual != NULL) {
        if (strcmp(atual->nome, nome) == 0) {
            return atual;
        }
        atual = atual->prox;
    }
    return NULL;
}

// Libera toda a memória alocada para o autômato
void liberarAutomato(Automato *ap) {
    Estados *estado_atual = ap->estados;
    while (estado_atual != NULL) {
        Transicao *transicao_atual = estado_atual->transicoes;
        while (transicao_atual != NULL) {
            Transicao *temp_t = transicao_atual;
            transicao_atual = transicao_atual->prox;
            free(temp_t->substituir_topo);
            free(temp_t);
        }
        Estados *temp_e = estado_atual;
        estado_atual = estado_atual->prox;
        free(temp_e->nome);
        free(temp_e);
    }
    free(ap->alfabeto_entrada);
    free(ap->alfabeto_pilha);
    free(ap);
}

// Função principal de simulação (recursiva)
void simular(Estados *estado_atual, const char *fita, int pos_fita, Pilha *pilha, char *caminho) {
    char estado_pilha[1024];
    char novo_caminho[4096];

    // Constrói a string de log do passo atual
    sprintf(estado_pilha, "(%s, %s, ", estado_atual->nome, fita + pos_fita);
    sprintf(novo_caminho, "%s -> %s", caminho, estado_pilha);
    imprimePilha(pilha);
    sprintf(novo_caminho + strlen(novo_caminho), ")");

    // Condição de parada: Fim da fita
    if (pos_fita == strlen(fita)) {
        if (estado_atual->eh_final) {
            printf("%s -> ACEITA\n", novo_caminho);
        } else {
            // Verifica se há transições vazias que levam a um estado final
            int aceito_por_vazio = 0;
            Transicao *t = estado_atual->transicoes;
            while(t != NULL) {
                if (t->leitura == '\0') { // Transição vazia
                    char topo = ehVazia(pilha) ? '\0' : pilha->info;
                    if (t->topo_pilha == '\0' || t->topo_pilha == topo) {
                         if (t->destino->eh_final) aceito_por_vazio = 1;
                    }
                }
                t = t->prox;
            }
             if (aceito_por_vazio) printf("%s -> ACEITA\n", novo_caminho);
             else printf("%s -> REJEITADA\n", novo_caminho);
        }
        liberarPilha(pilha);
        return;
    }

    int transicao_encontrada = 0;
    Transicao *t = estado_atual->transicoes;

    // Itera sobre todas as transições do estado atual
    while (t != NULL) {
        char char_fita = fita[pos_fita];
        char topo_pilha = ehVazia(pilha) ? '\0' : pilha->info;

        // Verifica se a transição é aplicável (com leitura de símbolo)
        if (t->leitura == char_fita && (t->topo_pilha == topo_pilha || t->topo_pilha == '\0')) {
            transicao_encontrada = 1;

            Pilha *nova_pilha = clonarPilha(pilha);
            if (t->topo_pilha != '\0') pop(&nova_pilha);
            if (strlen(t->substituir_topo) > 0) pushString(&nova_pilha, t->substituir_topo);

            simular(t->destino, fita, pos_fita + 1, nova_pilha, novo_caminho);
        }
        // Verifica transições vazias
        else if (t->leitura == '\0' && (t->topo_pilha == topo_pilha || t->topo_pilha == '\0')) {
             transicao_encontrada = 1;
             Pilha *nova_pilha_vazia = clonarPilha(pilha);
             if (t->topo_pilha != '\0') pop(&nova_pilha_vazia);
             if (strlen(t->substituir_topo) > 0) pushString(&nova_pilha_vazia, t->substituir_topo);

             simular(t->destino, fita, pos_fita, nova_pilha_vazia, novo_caminho);
        }

        t = t->prox;
    }

    if (!transicao_encontrada) {
        printf("%s -> REJEITADA (sem transicao possivel)\n", novo_caminho);
    }

    liberarPilha(pilha);
}


// --- Função de Leitura do JSON e Construção do Autômato --- //

Automato* carregarAutomatoDeJSON(const char* nome_arquivo) {
    // Leitura do arquivo
    FILE *f = fopen(nome_arquivo, "rb");
    if (f == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo '%s'\n", nome_arquivo);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long tamanho = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buffer = (char*)malloc(tamanho + 1);
    fread(buffer, 1, tamanho, f);
    fclose(f);
    buffer[tamanho] = '\0';

    // Parse do JSON
    cJSON *json = cJSON_Parse(buffer);
    free(buffer);
    if (json == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            fprintf(stderr, "Erro no JSON antes de: %s\n", error_ptr);
        }
        cJSON_Delete(json);
        return NULL;
    }

    Automato *ap = (Automato*)malloc(sizeof(Automato));
    ap->estados = NULL;

    // Extrair alfabetos
    cJSON *alfabeto_entrada_json = cJSON_GetObjectItemCaseSensitive(json, "alfabeto_entrada");
    // ... (implementar validação do alfabeto se necessário)

    cJSON *alfabeto_pilha_json = cJSON_GetObjectItemCaseSensitive(json, "alfabeto_pilha");
    // ...

    // Criar lista de estados
    cJSON *estados_json = cJSON_GetObjectItemCaseSensitive(json, "estados");
    cJSON *estado_json;
    cJSON_ArrayForEach(estado_json, estados_json) {
        Estados *novo_estado = (Estados*)malloc(sizeof(Estados));
        novo_estado->nome = strdup(estado_json->valuestring);
        novo_estado->eh_final = 0;
        novo_estado->transicoes = NULL;
        novo_estado->prox = ap->estados;
        ap->estados = novo_estado;
    }

    // Marcar estados finais
    cJSON *estados_finais_json = cJSON_GetObjectItemCaseSensitive(json, "estados_finais");
    cJSON *estado_final_json;
    cJSON_ArrayForEach(estado_final_json, estados_finais_json) {
        Estados *e = encontrarEstado(ap, estado_final_json->valuestring);
        if (e) e->eh_final = 1;
    }

    // Definir estado inicial
    cJSON *estado_inicial_json = cJSON_GetObjectItemCaseSensitive(json, "estado_inicial");
    ap->estado_inicial = encontrarEstado(ap, estado_inicial_json->valuestring);
    if (!ap->estado_inicial) {
         printf("Erro: Estado inicial definido no JSON nao existe na lista de estados.\n");
         cJSON_Delete(json);
         liberarAutomato(ap);
         return NULL;
    }

    // Criar transições
    cJSON *transicoes_json = cJSON_GetObjectItemCaseSensitive(json, "transicoes");
    cJSON *transicao_json;
    cJSON_ArrayForEach(transicao_json, transicoes_json) {
        const char *origem_str = cJSON_GetObjectItem(transicao_json, "estado_origem")->valuestring;
        const char *destino_str = cJSON_GetObjectItem(transicao_json, "estado_destino")->valuestring;
        const char *leitura_str = cJSON_GetObjectItem(transicao_json, "leitura")->valuestring;
        const char *topo_pilha_str = cJSON_GetObjectItem(transicao_json, "topo_pilha")->valuestring;
        const char *substituir_str = cJSON_GetObjectItem(transicao_json, "substituir_topo")->valuestring;

        Estados *origem = encontrarEstado(ap, origem_str);
        Estados *destino = encontrarEstado(ap, destino_str);

        if (!origem || !destino) {
            printf("Erro: Estado de origem ou destino em uma transicao nao foi encontrado.\n");
            continue; // Pula esta transição
        }

        Transicao *nova_transicao = (Transicao*)malloc(sizeof(Transicao));
        nova_transicao->leitura = (strlen(leitura_str) > 0) ? leitura_str[0] : '\0';
        nova_transicao->topo_pilha = (strlen(topo_pilha_str) > 0) ? topo_pilha_str[0] : '\0';
        nova_transicao->substituir_topo = strdup(substituir_str);
        nova_transicao->destino = destino;

        // Adiciona a transição no início da lista de transições do estado de origem
        nova_transicao->prox = origem->transicoes;
        origem->transicoes = nova_transicao;
    }

    cJSON_Delete(json);
    return ap;
}

// --- Função Principal --- //

int main() {
    char nome_arquivo[100];

    printf("Digite o nome do arquivo JSON que descreve o Automato de Pilha: ");
    scanf("%s", nome_arquivo);

    Automato *ap = carregarAutomatoDeJSON(nome_arquivo);
    if (ap == NULL) {
        return 1; // Encerra se houver erro ao carregar o automato
    }

    printf("\nAutomato carregado com sucesso!\n");

    char fita[256];
    while (1) {
        printf("\nDigite a cadeia para ser processada (ou 'sair' para terminar): ");
        scanf("%s", fita);

        if (strcmp(fita, "sair") == 0) {
            break;
        }

        printf("\n--- Simulandos todas as possibilidades para a cadeia '%s' ---\n", fita);

        Pilha *pilha_inicial;
        criaPilha(&pilha_inicial);

        char caminho_inicial[100];
        sprintf(caminho_inicial, "");

        simular(ap->estado_inicial, fita, 0, pilha_inicial, caminho_inicial);
        printf("-----------------------------------------------------------\n");
    }

    liberarAutomato(ap);
    printf("Programa encerrado.\n");
    return 0;
}