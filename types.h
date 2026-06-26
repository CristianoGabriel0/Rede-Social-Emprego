#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <time.h>

/* ── constantes  */
#define TAM_HASH      101
#define MAX_STRING    200
#define MAX_USERS     500
#define MAX_VAGAS     500
#define MAX_CANDS     2000
#define MAX_ADJ       500
#define MAX_NOTIFS    50

/* tamanhos de campo */
#define MAX_NOME   MAX_STRING
#define MAX_EMAIL  MAX_STRING
#define MAX_PASS   MAX_STRING
#define MAX_DESC   500
#define MAX_LOCAL  MAX_STRING
#define MAX_AREA   MAX_STRING

/* ficheiros de persistência */
#define FICHEIRO_USERS  "dados_users.dat"
#define FICHEIRO_VAGAS  "dados_vagas.dat"
#define FICHEIRO_CANDS  "dados_cands.dat"
#define FICHEIRO_GRAFO  "dados_grafo.dat"

/* ── enumeradores � */
typedef enum { CANDIDATO, EMPRESA }                      TipoUtilizador;
typedef enum { ATIVA, PREENCHIDA, CANCELADA }            EstadoVaga;
typedef enum { PENDENTE, EM_ANALISE, ACEITE, REJEITADO } EstadoCandidatura;

/* ── notificação  */
typedef struct {
    int  lida;
    char mensagem[MAX_STRING];
    char data[20];
} Notificacao;

/* ── entidades base  */
typedef struct {
    int            id;
    char           nome[MAX_STRING];
    char           email[MAX_STRING];
    char           senha[MAX_STRING];
    TipoUtilizador tipo;
    char           area[MAX_STRING];
    char           bio[MAX_DESC];
    int            num_vagas;
    int            vagas_ids[MAX_VAGAS];
    int            n_notifs;
    Notificacao    notificacoes[MAX_NOTIFS];
} Utilizador;

typedef struct {
    int          id;
    int          empresa_id;
    char         titulo[MAX_STRING];
    char         descricao[MAX_DESC];
    int          ativa;
    EstadoVaga   estado;
    char         area[MAX_STRING];
    char         local[MAX_STRING];
    char         data_pub[20];
} Vaga;

typedef struct {
    int               id;
    int               id_candidato;
    int               id_vaga;
    EstadoCandidatura estado;
    char              data[20];
} Candidatura;

/* ── nó da Hash (encadeamento externo)  */
typedef struct HashNode {
    char            email[MAX_EMAIL];
    int             user_id;
    struct HashNode *prox;
} HashNode;

typedef struct {
    HashNode *buckets[TAM_HASH];
} HashTable;

/* No da AVL (por id de candidatura)  */
typedef struct NoAVL {
    Candidatura  candidatura;
    struct NoAVL *esquerda;
    struct NoAVL *direita;
    int           altura;
} NoAVL;

/* grafo de adjacências  */
typedef struct AdjNode {
    int             user_id;
    struct AdjNode *prox;
} AdjNode;

typedef struct {
    AdjNode *adj[MAX_ADJ];
    int      n_users;
} Grafo;

/*  sistema (estado global)  */
typedef struct {
    Utilizador users[MAX_USERS];
    int        n_users;

    Vaga       vagas[MAX_VAGAS];
    int        n_vagas;

    NoAVL     *avl_root;
    int        n_cands;
    int        next_cand_id;

    HashTable  ht;
    Grafo      grafo;

    int        user_logado;   /* -1 = nenhum */
} Sistema;

#endif /* TYPES_H */
