#ifndef AVL_H
#define AVL_H

#include "types.h"


static int avl_altura(NoAVL *n) { return n ? n->altura : 0; }
static int avl_max(int a, int b) { return a > b ? a : b; }

static void avl_atualizar_altura(NoAVL *n) {
    if (n)
        n->altura = avl_max(avl_altura(n->esquerda), avl_altura(n->direita)) + 1;
}

static int obter_balanco(NoAVL *n) {
    return n ? avl_altura(n->esquerda) - avl_altura(n->direita) : 0;
}

/* ── rotações ────────────────────────────────────────── */
static NoAVL *rotacionar_direita(NoAVL *y) {
    NoAVL *x  = y->esquerda;
    NoAVL *T2 = x->direita;
    x->direita  = y;
    y->esquerda = T2;
    avl_atualizar_altura(y);
    avl_atualizar_altura(x);
    return x;
}

static NoAVL *rotacionar_esquerda(NoAVL *x) {
    NoAVL *y  = x->direita;
    NoAVL *T2 = y->esquerda;
    y->esquerda = x;
    x->direita  = T2;
    avl_atualizar_altura(x);
    avl_atualizar_altura(y);
    return y;
}

/* ── balancear ───────────────────────────────────────── */
static NoAVL *balancear(NoAVL *n) {
    avl_atualizar_altura(n);
    int f = obter_balanco(n);

    /* esquerda pesada */
    if (f > 1) {
        if (obter_balanco(n->esquerda) < 0)          /* esq-dir */
            n->esquerda = rotacionar_esquerda(n->esquerda);
        return rotacionar_direita(n);
    }
    /* direita pesada */
    if (f < -1) {
        if (obter_balanco(n->direita) > 0)            /* dir-esq */
            n->direita = rotacionar_direita(n->direita);
        return rotacionar_esquerda(n);
    }
    return n;
}

/* ── inserir ─────────────────────────────────────────── */
NoAVL *inserirAVL(NoAVL *raiz, Candidatura c) {
    if (!raiz) {
        NoAVL *novo = (NoAVL *)malloc(sizeof(NoAVL));
        if (!novo) { fputs("  [ERRO] sem memória (inserirAVL)\n", stderr); return NULL; }
        novo->candidatura = c;
        novo->esquerda = novo->direita = NULL;
        novo->altura = 1;
        return novo;
    }
    if (c.id < raiz->candidatura.id)
        raiz->esquerda = inserirAVL(raiz->esquerda, c);
    else if (c.id > raiz->candidatura.id)
        raiz->direita = inserirAVL(raiz->direita, c);
    else
        return raiz; /* duplicado */

    return balancear(raiz);
}

/* ── buscar por id ───────────────────────────────────── */
NoAVL *buscarAVL(NoAVL *raiz, int id) {
    if (!raiz)                     return NULL;
    if (id == raiz->candidatura.id) return raiz;
    if (id <  raiz->candidatura.id) return buscarAVL(raiz->esquerda, id);
    return buscarAVL(raiz->direita, id);
}

/* ── mínimo ──────────────────────────────────────────── */
static NoAVL *minimo_avl(NoAVL *n) {
    while (n->esquerda) n = n->esquerda;
    return n;
}

/* ── remover ─────────────────────────────────────────── */
NoAVL *removerAVL(NoAVL *raiz, int id) {
    if (!raiz) return NULL;
    if (id < raiz->candidatura.id)
        raiz->esquerda = removerAVL(raiz->esquerda, id);
    else if (id > raiz->candidatura.id)
        raiz->direita  = removerAVL(raiz->direita, id);
    else {
        if (!raiz->esquerda || !raiz->direita) {
            NoAVL *tmp = raiz->esquerda ? raiz->esquerda : raiz->direita;
            free(raiz);
            return tmp;
        }
        NoAVL *suc = minimo_avl(raiz->direita);
        raiz->candidatura = suc->candidatura;
        raiz->direita = removerAVL(raiz->direita, suc->candidatura.id);
    }
    return balancear(raiz);
}

/* ── helpers de apresentação ─────────────────────────── */
static const char *estado_str(EstadoCandidatura e) {
    switch (e) {
        case ACEITE:    return "ACEITE";
        case REJEITADO: return "REJEITADO";
        case EM_ANALISE: return "EM_ANALISE";
        default:        return "PENDENTE";
    }
}

/* ── listar candidaturas de uma vaga (in-order) ──────── */
void listarAVL_por_vaga(NoAVL *raiz, int id_vaga) {
    if (!raiz) return;
    listarAVL_por_vaga(raiz->esquerda, id_vaga);
    if (raiz->candidatura.id_vaga == id_vaga)
        printf("    [Candidatura #%d] Candidato #%d | Data: %s | Estado: %s\n",
               raiz->candidatura.id,
               raiz->candidatura.id_candidato,
               raiz->candidatura.data,
               estado_str(raiz->candidatura.estado));
    listarAVL_por_vaga(raiz->direita, id_vaga);
}

/* ── listar candidaturas de um candidato (in-order) ──── */
void listarAVL_por_candidato(NoAVL *raiz, int id_candidato) {
    if (!raiz) return;
    listarAVL_por_candidato(raiz->esquerda, id_candidato);
    if (raiz->candidatura.id_candidato == id_candidato)
        printf("    [Candidatura #%d] Vaga #%d | Data: %s | Estado: %s\n",
               raiz->candidatura.id,
               raiz->candidatura.id_vaga,
               raiz->candidatura.data,
               estado_str(raiz->candidatura.estado));
    listarAVL_por_candidato(raiz->direita, id_candidato);
}

/* ── verificar duplicado (candidato já se candidatou a esta vaga) ── */
void checkAVL_dup(NoAVL *raiz, int id_candidato, int id_vaga, int *found) {
    if (!raiz || *found) return;
    if (raiz->candidatura.id_candidato == id_candidato &&
        raiz->candidatura.id_vaga      == id_vaga)
        *found = 1;
    checkAVL_dup(raiz->esquerda, id_candidato, id_vaga, found);
    checkAVL_dup(raiz->direita,  id_candidato, id_vaga, found);
}

/* ── libertar ────────────────────────────────────────── */
void liberarAVL(NoAVL *raiz) {
    if (!raiz) return;
    liberarAVL(raiz->esquerda);
    liberarAVL(raiz->direita);
    free(raiz);
}

#endif 
