#ifndef GRAFOS_H
#define GRAFOS_H

#include "types.h"

/*  inicializar */
void grafo_init(Grafo *g) {
	int i;
    for (i = 0; i < MAX_ADJ; i++)
        g->adj[i] = NULL;
    g->n_users = 0;
}

/*  adicionar aresta dirigida (interno) */
static void grafo_add_adj(Grafo *g, int origem, int destino) {
    AdjNode *no = (AdjNode *)malloc(sizeof(AdjNode));
    if (!no) { fputs("  [ERRO] sem mem√≥ria (grafo_add_adj)\n", stderr); return; }
    no->user_id = destino;
    no->prox    = g->adj[origem];
    g->adj[origem] = no;
}

/* conectar dois utilizadores (bidirecional)  */
/* retorna 1 se conectou, 0 se j· existia ou invalido     */
int grafo_conectar(Grafo *g, int a, int b) {
    if (a < 0 || b < 0 || a >= MAX_ADJ || b >= MAX_ADJ) return 0;
    if (a == b) return 0;
    /* verificar se j· existe */
    AdjNode *cur = g->adj[a];
    while (cur) {
        if (cur->user_id == b) return 0;
        cur = cur->prox;
    }
    grafo_add_adj(g, a, b);
    grafo_add_adj(g, b, a);
    return 1;
}

/* verificar se dois utilizadores est„o conectados  */
int grafo_sao_conectados(Grafo *g, int a, int b) {
    AdjNode *cur = g->adj[a];
    while (cur) {
        if (cur->user_id == b) return 1;
        cur = cur->prox;
    }
    return 0;
}

/*  listar conexıes de um utilizador  */
void grafo_listar_conexoes(Grafo *g, int user_id,
                            Utilizador *users, int n_users) {
    AdjNode *cur = g->adj[user_id];
    if (!cur) { puts("    (sem conex√µes)"); return; }
    while (cur) {
        const char *nome = "?";
        int i;
        for ( i = 0; i < n_users; i++)
            if (users[i].id == cur->user_id) { nome = users[i].nome; break; }
        printf("    %s (id %d)\n", nome, cur->user_id);
        cur = cur->prox;
    }
}

/*  sugerir conexıess de 2.∫ grau (BFS)  */
void grafo_sugerir(Grafo *g, int user_id,
                   Utilizador *users, int n_users) {
    int visitado[MAX_ADJ] = {0};
    int fila[MAX_ADJ];
    int ini = 0, fim = 0;

    visitado[user_id] = 1;

    /* marcar 1.¬∫ grau como visitado */
    AdjNode *cur = g->adj[user_id];
    while (cur) { visitado[cur->user_id] = 1; cur = cur->prox; }

    /* enfileirar 1.¬∫ grau para processar os seus vizinhos */
    cur = g->adj[user_id];
    while (cur) { fila[fim++] = cur->user_id; cur = cur->prox; }

    int sugestoes = 0;
    while (ini < fim) {
        int v = fila[ini++];
        AdjNode *viz = g->adj[v];
        while (viz) {
            int w = viz->user_id;
            if (!visitado[w]) {
                visitado[w] = 1;
                const char *nome = "?";
                int i;
                for ( i = 0; i < n_users; i++)
                    if (users[i].id == w) { nome = users[i].nome; break; }
                printf("    ‚Üí %s (id %d)\n", nome, w);
                sugestoes++;
            }
            viz = viz->prox;
        }
    }
    if (!sugestoes) puts("    (sem sugestıes)");
}

/*  libertar memoria  */
void grafo_liberar(Grafo *g) {
	int i;
    for (i = 0; i < MAX_ADJ; i++) {
        AdjNode *cur = g->adj[i];
        while (cur) {
            AdjNode *tmp = cur;
            cur = cur->prox;
            free(tmp);
        }
        g->adj[i] = NULL;
    }
}

#endif /* GRAFOS_H */
