#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "types.h"
#include "hash.h"
#include "avl.h"
#include "grafos.h"

/* ══════════════════════════════════════════════════════
   ESCRITA DE FICHEIROS
   ══════════════════════════════════════════════════════ */

/* Grava todos os utilizadores em ficheiro binário */
int gravar_users(Sistema *s) {
    FILE *f = fopen(FICHEIRO_USERS, "wb");
    if (!f) {
        fprintf(stderr, "  [ERRO] Não foi possível abrir %s para escrita.\n", FICHEIRO_USERS);
        return 0;
    }
    fwrite(&s->n_users, sizeof(int), 1, f);
    fwrite(s->users, sizeof(Utilizador), s->n_users, f);
    fclose(f);
    return 1;
}

/* Grava todas as vagas em ficheiro binário */
int gravar_vagas(Sistema *s) {
    FILE *f = fopen(FICHEIRO_VAGAS, "wb");
    if (!f) {
        fprintf(stderr, "  [ERRO] Não foi possível abrir %s para escrita.\n", FICHEIRO_VAGAS);
        return 0;
    }
    fwrite(&s->n_vagas, sizeof(int), 1, f);
    fwrite(s->vagas, sizeof(Vaga), s->n_vagas, f);
    fclose(f);
    return 1;
}

/* Percorre AVL in-order e escreve candidaturas */
static void avl_escrever_inorder(NoAVL *raiz, FILE *f, int *count) {
    if (!raiz) return;
    avl_escrever_inorder(raiz->esquerda, f, count);
    fwrite(&raiz->candidatura, sizeof(Candidatura), 1, f);
    (*count)++;
    avl_escrever_inorder(raiz->direita, f, count);
}

/* Grava candidaturas da AVL em ficheiro */
int gravar_candidaturas(Sistema *s) {
    FILE *f = fopen(FICHEIRO_CANDS, "wb");
    if (!f) {
        fprintf(stderr, "  [ERRO] Não foi possível abrir %s para escrita.\n", FICHEIRO_CANDS);
        return 0;
    }
    /* placeholder para count, preenchido depois */
    int count = 0;
    long pos_count = ftell(f);
    fwrite(&count, sizeof(int), 1, f);
    fwrite(&s->next_cand_id, sizeof(int), 1, f);
    avl_escrever_inorder(s->avl_root, f, &count);
    /* voltar e escrever count real */
    fseek(f, pos_count, SEEK_SET);
    fwrite(&count, sizeof(int), 1, f);
    fclose(f);
    return 1;
}

/* Grava arestas do grafo (pares a→b, apenas uma direção para evitar duplicar) */
int gravar_grafo(Sistema *s) {
    FILE *f = fopen(FICHEIRO_GRAFO, "wb");
    if (!f) {
        fprintf(stderr, "  [ERRO] Não foi possível abrir %s para escrita.\n", FICHEIRO_GRAFO);
        return 0;
    }
    int i;
    /* conta arestas únicas (a < b) */
    int n_arestas = 0;
    for (i = 0; i < MAX_ADJ; i++) {
        AdjNode *cur = s->grafo.adj[i];
        while (cur) {
            if (cur->user_id > i) n_arestas++;
            cur = cur->prox;
        }
    }
    fwrite(&n_arestas, sizeof(int), 1, f);
    for (i = 0; i < MAX_ADJ; i++) {
        AdjNode *cur = s->grafo.adj[i];
        while (cur) {
            if (cur->user_id > i) {
                fwrite(&i,            sizeof(int), 1, f);
                fwrite(&cur->user_id, sizeof(int), 1, f);
            }
            cur = cur->prox;
        }
    }
    fclose(f);
    return 1;
}

/* Grava tudo de uma vez */
void gravar_tudo(Sistema *s) {
    int ok = 1;
    ok &= gravar_users(s);
    ok &= gravar_vagas(s);
    ok &= gravar_candidaturas(s);
    ok &= gravar_grafo(s);
    if (ok) puts("  [OK] Dados gravados com sucesso.");
    else    puts("  [AVISO] Alguns ficheiros não foram gravados.");
}

/* ══════════════════════════════════════════════════════
   LEITURA DE FICHEIROS
   ══════════════════════════════════════════════════════ */

/* Carrega utilizadores do ficheiro e reconstrói a hash table */
int carregar_users(Sistema *s) {
    FILE *f = fopen(FICHEIRO_USERS, "rb");
    if (!f) return 0;  /* ficheiro ainda não existe – normal na 1ª execução */

    int n;
    if (fread(&n, sizeof(int), 1, f) != 1 || n < 0 || n > MAX_USERS) {
        fclose(f); return 0;
    }
    if (fread(s->users, sizeof(Utilizador), n, f) != (size_t)n) {
        fclose(f); return 0;
    }
    s->n_users = n;

    /* reconstrói hash table */
    int i;
    for (i = 0; i < n; i++)
        ht_inserir(&s->ht, s->users[i].email, s->users[i].id);

    fclose(f);
    return 1;
}

/* Carrega vagas do ficheiro */
int carregar_vagas(Sistema *s) {
    FILE *f = fopen(FICHEIRO_VAGAS, "rb");
    if (!f) return 0;

    int n;
    if (fread(&n, sizeof(int), 1, f) != 1 || n < 0 || n > MAX_VAGAS) {
        fclose(f); return 0;
    }
    if (fread(s->vagas, sizeof(Vaga), n, f) != (size_t)n) {
        fclose(f); return 0;
    }
    s->n_vagas = n;
    fclose(f);
    return 1;
}

/* Carrega candidaturas e reconstrói AVL */
int carregar_candidaturas(Sistema *s) {
    FILE *f = fopen(FICHEIRO_CANDS, "rb");
    if (!f) return 0;

    int n, next_id;
    if (fread(&n,       sizeof(int), 1, f) != 1) { fclose(f); return 0; }
    if (fread(&next_id, sizeof(int), 1, f) != 1) { fclose(f); return 0; }

    s->next_cand_id = next_id;
    s->n_cands      = 0;
    s->avl_root     = NULL;

    int i;
    for (i = 0; i < n; i++) {
        Candidatura c;
        if (fread(&c, sizeof(Candidatura), 1, f) != 1) break;
        s->avl_root = inserirAVL(s->avl_root, c);
        s->n_cands++;
    }
    fclose(f);
    return 1;
}

/* Carrega arestas do grafo */
int carregar_grafo(Sistema *s) {
    FILE *f = fopen(FICHEIRO_GRAFO, "rb");
    if (!f) return 0;

    int n_arestas;
    if (fread(&n_arestas, sizeof(int), 1, f) != 1) { fclose(f); return 0; }

    int i;
    for (i = 0; i < n_arestas; i++) {
        int a, b;
        if (fread(&a, sizeof(int), 1, f) != 1) break;
        if (fread(&b, sizeof(int), 1, f) != 1) break;
        grafo_conectar(&s->grafo, a, b);
    }
    fclose(f);
    return 1;
}

/* Carrega tudo ao iniciar */
int carregar_tudo(Sistema *s) {
    int u = carregar_users(s);
    int v = carregar_vagas(s);
    int c = carregar_candidaturas(s);
    int g = carregar_grafo(s);
    if (u || v || c || g) {
        printf("  [OK] Dados carregados: %d utilizadores, %d vagas, %d candidaturas.\n",
               s->n_users, s->n_vagas, s->n_cands);
        return 1;
    }
    puts("  [INFO] Nenhum dado anterior encontrado. Início com sistema limpo.");
    return 0;
}

/* 
   EXPORTAÇÃO LEGÍVEL (TXT)
   � */

static const char *tipo_str(TipoUtilizador t) {
    return t == CANDIDATO ? "Candidato" : "Empresa";
}
static const char *estado_vaga_str(int ativa) {
    return ativa ? "Aberta" : "Fechada";
}

void exportar_relatorio(Sistema *s) {
    FILE *f = fopen("relatorio.txt", "w");
    if (!f) { puts("  [ERRO] Não foi possível criar relatorio.txt"); return; }

    time_t t = time(NULL);
    fprintf(f, "========================================\n");
    fprintf(f, " LINKDIN-AO - RELATÓRIO DO SISTEMA\n");
    fprintf(f, " Gerado em: %s", ctime(&t));
    fprintf(f, "========================================\n\n");

    fprintf(f, "── UTILIZADORES (%d) ──\n", s->n_users);
    int i;
    for (i = 0; i < s->n_users; i++) {
        Utilizador *u = &s->users[i];
        fprintf(f, "  [#%d] %s | %s | %s | Área: %s\n",
                u->id, u->nome, u->email, tipo_str(u->tipo), u->area);
    }

    fprintf(f, "\n── VAGAS (%d) ──\n", s->n_vagas);
    for (i = 0; i < s->n_vagas; i++) {
        Vaga *v = &s->vagas[i];
        fprintf(f, "  [Vaga #%d] %s | Empresa #%d | %s | %s | %s\n",
                v->id, v->titulo, v->empresa_id, v->area, v->local,
                estado_vaga_str(v->ativa));
        fprintf(f, "    Descrição: %s\n", v->descricao);
    }

    fprintf(f, "\n── CONEXÕES ──\n");
    for (i = 0; i < MAX_ADJ; i++) {
        AdjNode *cur = s->grafo.adj[i];
        if (!cur) continue;
        /* nome do utilizador i */
        const char *nome_a = "?";
        int j;
        for (j = 0; j < s->n_users; j++)
            if (s->users[j].id == i) { nome_a = s->users[j].nome; break; }
        while (cur) {
            if (cur->user_id > i) {
                const char *nome_b = "?";
                for (j = 0; j < s->n_users; j++)
                    if (s->users[j].id == cur->user_id) { nome_b = s->users[j].nome; break; }
                fprintf(f, "  %s ↔ %s\n", nome_a, nome_b);
            }
            cur = cur->prox;
        }
    }

    fclose(f);
    puts("  [OK] Relatório exportado para relatorio.txt");
}

#endif 
