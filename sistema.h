#ifndef SISTEMA_H
#define SISTEMA_H

#include "types.h"
#include "hash.h"
#include "avl.h"
#include "grafos.h"
#include "persistencia.h"

/* �
   INICIALIZA��O / DESTRUI��O */

void sistema_init(Sistema *s) {
    s->n_users      = 0;
    s->n_vagas      = 0;
    s->n_cands      = 0;
    s->next_cand_id = 1;
    s->avl_root     = NULL;
    s->user_logado  = -1;
    ht_init(&s->ht);
    grafo_init(&s->grafo);
}

void sistema_destroy(Sistema *s) {
    gravar_tudo(s);
    ht_liberar(&s->ht);
    liberarAVL(s->avl_root);
    grafo_liberar(&s->grafo);
}

/* 
   UTILIDADES INTERNAS
 */

Utilizador *find_user_by_id(Sistema *s, int id) {
    int i;
    for (i = 0; i < s->n_users; i++)
        if (s->users[i].id == id) return &s->users[i];
    return NULL;
}

Vaga *find_vaga_by_id(Sistema *s, int id) {
    int i;
    for (i = 0; i < s->n_vagas; i++)
        if (s->vagas[i].id == id) return &s->vagas[i];
    return NULL;
}

static void data_hoje(char *buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, 20, "%d/%m/%Y", tm_info);
}

/* Adiciona notifica��o a um utilizador */
static void notificar(Utilizador *u, const char *msg) {
    if (!u || u->n_notifs >= MAX_NOTIFS) return;
    Notificacao *n = &u->notificacoes[u->n_notifs++];
    n->lida = 0;
    strncpy(n->mensagem, msg, MAX_STRING - 1);
    n->mensagem[MAX_STRING - 1] = '\0';
    data_hoje(n->data);
}

static const char *estado_cand_str(EstadoCandidatura e) {
    switch (e) {
        case ACEITE:     return "ACEITE";
        case REJEITADO:  return "REJEITADO";
        case EM_ANALISE: return "EM ANÁLISE";
        default:         return "PENDENTE";
    }
}

/* �
   NOTIFICA��ES
*/

void ver_notificacoes(Sistema *s) {
    if (s->user_logado == -1) { puts("  Sem sess�o iniciada."); return; }
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u) return;

    int nao_lidas = 0;
    int i;
    for (i = 0; i < u->n_notifs; i++)
        if (!u->notificacoes[i].lida) nao_lidas++;

    printf("\n  *** Notifica��es (%d n�o lidas) ***\n", nao_lidas);
    if (u->n_notifs == 0) { puts("  (sem notifica��es)"); return; }

    for (i = 0; i < u->n_notifs; i++) {
        Notificacao *n = &u->notificacoes[i];
        printf("  %s [%s] %s\n",
               n->lida ? "  " : "●",
               n->data,
               n->mensagem);
        n->lida = 1;
    }
}

int contar_notifs_nao_lidas(Sistema *s) {
    if (s->user_logado == -1) return 0;
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u) return 0;
    int count = 0, i;
    for (i = 0; i < u->n_notifs; i++)
        if (!u->notificacoes[i].lida) count++;
    return count;
}

/* 
   AUTENTICA��O
*/

int registar(Sistema *s, const char *nome, const char *email,
             const char *senha, TipoUtilizador tipo,
             const char *area, const char *bio) {
    if (s->n_users >= MAX_USERS) { puts("  Limite de utilizadores atingido."); return 0; }
    if (ht_buscar(&s->ht, email) != -1) { puts("  Email já registado."); return 0; }
    if (strlen(senha) < 4) { puts("  Senha demasiado curta (mínimo 4 caracteres)."); return 0; }

    Utilizador *u  = &s->users[s->n_users];
    u->id          = s->n_users;
    u->tipo        = tipo;
    u->num_vagas   = 0;
    u->n_notifs    = 0;
    strncpy(u->nome,  nome,  MAX_STRING - 1); u->nome[MAX_STRING - 1]  = '\0';
    strncpy(u->email, email, MAX_STRING - 1); u->email[MAX_STRING - 1] = '\0';
    strncpy(u->senha, senha, MAX_STRING - 1); u->senha[MAX_STRING - 1] = '\0';
    strncpy(u->area,  area,  MAX_STRING - 1); u->area[MAX_STRING - 1]  = '\0';
    strncpy(u->bio,   bio,   MAX_DESC    - 1); u->bio[MAX_DESC - 1]    = '\0';

    ht_inserir(&s->ht, email, u->id);
    s->n_users++;
    printf("  ✔ Utilizador '%s' registado com ID %d.\n", nome, u->id);

    notificar(u, "Bem-vindo à rede LinkdinAO! Complete o seu perfil.");
    gravar_users(s);
    return 1;
}

int login(Sistema *s, const char *email, const char *senha) {
    int id = ht_buscar(&s->ht, email);
    if (id == -1) { puts("  Email não encontrado."); return 0; }
    Utilizador *u = find_user_by_id(s, id);
    if (!u || strcmp(u->senha, senha) != 0) { puts("  Senha incorrecta."); return 0; }
    s->user_logado = id;
    int notifs = contar_notifs_nao_lidas(s);
    printf("  ✔ Bem-vindo de volta, %s!", u->nome);
    if (notifs > 0)
        printf(" (%d notificação(ões) não lida(s))", notifs);
    puts("");
    return 1;
}

void logout(Sistema *s) {
    gravar_tudo(s);
    s->user_logado = -1;
    puts("  Sessão terminada. Dados guardados.");
}

/* ══════════════════════════════════════════════════════
   VAGAS
   ══════════════════════════════════════════════════════ */

int publicar_vaga(Sistema *s, const char *titulo, const char *desc,
                  const char *local, const char *area) {
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u || u->tipo != EMPRESA)  { puts("  Apenas empresas podem publicar vagas."); return 0; }
    if (s->n_vagas >= MAX_VAGAS)   { puts("  Limite de vagas atingido."); return 0; }

    Vaga *v       = &s->vagas[s->n_vagas];
    v->id         = s->n_vagas;
    v->empresa_id = u->id;
    v->ativa      = 1;
    v->estado     = ATIVA;
    strncpy(v->titulo,    titulo, MAX_STRING - 1); v->titulo[MAX_STRING - 1]    = '\0';
    strncpy(v->descricao, desc,   MAX_DESC    - 1); v->descricao[MAX_DESC - 1]  = '\0';
    strncpy(v->local,     local,  MAX_STRING - 1); v->local[MAX_STRING - 1]     = '\0';
    strncpy(v->area,      area,   MAX_STRING - 1); v->area[MAX_STRING - 1]      = '\0';
    data_hoje(v->data_pub);

    if (u->num_vagas < MAX_VAGAS)
        u->vagas_ids[u->num_vagas++] = v->id;

    printf("  ✔ Vaga '%s' publicada com ID %d.\n", titulo, v->id);
    s->n_vagas++;
    gravar_vagas(s);

    /* notificar conexões da empresa */
    AdjNode *con = s->grafo.adj[u->id];
    char msg[MAX_STRING];
    while (con) {
        Utilizador *c = find_user_by_id(s, con->user_id);
        if (c && c->tipo == CANDIDATO) {
            snprintf(msg, MAX_STRING, "Nova vaga de '%s': %s (%s)", u->nome, titulo, area);
            notificar(c, msg);
        }
        con = con->prox;
    }
    return 1;
}

void listar_vagas(Sistema *s, const char *filtro_area) {
    int encontrou = 0, i;
    puts("  ┌──────────────────────────────────────────────────┐");
    puts("  │                   VAGAS ABERTAS                  │");
    puts("  ├──────────────────────────────────────────────────┤");
    for (i = 0; i < s->n_vagas; i++) {
        Vaga *v = &s->vagas[i];
        if (!v->ativa) continue;
        if (filtro_area && filtro_area[0] != '\0' &&
            strstr(v->area, filtro_area) == NULL) continue;
        Utilizador *emp = find_user_by_id(s, v->empresa_id);
        printf("  │ #%-3d %-20s %-12s %-10s│\n",
               v->id, v->titulo,
               emp ? emp->nome : "?",
               v->local);
        encontrou = 1;
    }
    if (!encontrou) puts("  │           Nenhuma vaga encontrada.               │");
    puts("  └──────────────────────────────────────────────────┘");
}

void ver_vaga_detalhe(Sistema *s, int id_vaga) {
    Vaga *v = find_vaga_by_id(s, id_vaga);
    if (!v) { puts("  Vaga não encontrada."); return; }
    Utilizador *emp = find_user_by_id(s, v->empresa_id);
    printf("\n  ══ Vaga #%d ══════════════════════════\n", v->id);
    printf("  Título   : %s\n",  v->titulo);
    printf("  Empresa  : %s\n",  emp ? emp->nome : "?");
    printf("  Área     : %s\n",  v->area);
    printf("  Local    : %s\n",  v->local);
    printf("  Estado   : %s\n",  v->ativa ? "Aberta" : "Fechada");
    printf("  Publicada: %s\n",  v->data_pub);
    printf("  Descrição:\n    %s\n\n", v->descricao);
}

int fechar_vaga(Sistema *s, int id_vaga) {
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u || u->tipo != EMPRESA) { puts("  Apenas empresas."); return 0; }
    Vaga *v = find_vaga_by_id(s, id_vaga);
    if (!v || v->empresa_id != u->id) { puts("  Vaga não pertence a esta empresa."); return 0; }
    v->ativa  = 0;
    v->estado = CANCELADA;
    printf("  ✔ Vaga #%d fechada.\n", id_vaga);
    gravar_vagas(s);
    return 1;
}

/* ══════════════════════════════════════════════════════
   CANDIDATURAS
   ══════════════════════════════════════════════════════ */

int candidatar(Sistema *s, int id_vaga) {
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u || u->tipo != CANDIDATO) { puts("  Apenas candidatos podem candidatar-se."); return 0; }

    Vaga *v = find_vaga_by_id(s, id_vaga);
    if (!v || !v->ativa) { puts("  Vaga não encontrada ou fechada."); return 0; }

    int already = 0;
    checkAVL_dup(s->avl_root, u->id, id_vaga, &already);
    if (already) { puts("  Já se candidatou a esta vaga."); return 0; }

    if (s->n_cands >= MAX_CANDS) { puts("  Limite de candidaturas atingido."); return 0; }

    Candidatura c;
    c.id           = s->next_cand_id++;
    c.id_candidato = u->id;
    c.id_vaga      = v->id;
    c.estado       = PENDENTE;
    data_hoje(c.data);

    s->avl_root = inserirAVL(s->avl_root, c);
    s->n_cands++;
    printf("  ✔ Candidatura #%d submetida para '%s'.\n", c.id, v->titulo);

    /* notificar a empresa */
    Utilizador *emp = find_user_by_id(s, v->empresa_id);
    if (emp) {
        char msg[MAX_STRING];
        snprintf(msg, MAX_STRING, "Nova candidatura de '%s' para a vaga '%s'.",
                 u->nome, v->titulo);
        notificar(emp, msg);
    }
    gravar_candidaturas(s);
    return 1;
}

int atualizar_candidatura(Sistema *s, int cand_id, EstadoCandidatura novo_estado) {
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u || u->tipo != EMPRESA) { puts("  Apenas empresas podem atualizar candidaturas."); return 0; }

    NoAVL *no = buscarAVL(s->avl_root, cand_id);
    if (!no) { puts("  Candidatura não encontrada."); return 0; }

    Vaga *v = find_vaga_by_id(s, no->candidatura.id_vaga);
    if (!v || v->empresa_id != u->id) { puts("  Sem permissão para esta candidatura."); return 0; }

    no->candidatura.estado = novo_estado;
    printf("  ✔ Candidatura #%d atualizada para %s.\n", cand_id, estado_cand_str(novo_estado));

    /* notificar o candidato */
    Utilizador *cand = find_user_by_id(s, no->candidatura.id_candidato);
    if (cand) {
        char msg[MAX_STRING];
        snprintf(msg, MAX_STRING, "A sua candidatura #%d para '%s' foi %s.",
                 cand_id, v->titulo, estado_cand_str(novo_estado));
        notificar(cand, msg);
    }
    gravar_candidaturas(s);
    return 1;
}

/* ══════════════════════════════════════════════════════
   REDE DE CONEXÕES
   ══════════════════════════════════════════════════════ */

int adicionar_conexao(Sistema *s, int outro_id) {
    if (s->user_logado == -1) { puts("  Sem sessão iniciada."); return 0; }
    if (outro_id == s->user_logado) { puts("  Não pode conectar-se a si próprio."); return 0; }
    Utilizador *outro = find_user_by_id(s, outro_id);
    if (!outro) { puts("  Utilizador não encontrado."); return 0; }
    if (grafo_conectar(&s->grafo, s->user_logado, outro_id)) {
        printf("  ✔ Conectado com %s.\n", outro->nome);
        Utilizador *eu = find_user_by_id(s, s->user_logado);
        char msg[MAX_STRING];
        snprintf(msg, MAX_STRING, "%s adicionou-o como conexão.", eu ? eu->nome : "?");
        notificar(outro, msg);
        gravar_grafo(s);
        return 1;
    }
    puts("  Já está conectado com este utilizador.");
    return 0;
}

void ver_conexoes(Sistema *s) {
    if (s->user_logado == -1) { puts("  Sem sessão iniciada."); return; }
    Utilizador *u = find_user_by_id(s, s->user_logado);
    printf("  Conexões de %s:\n", u->nome);
    grafo_listar_conexoes(&s->grafo, s->user_logado, s->users, s->n_users);
}

void sugerir_conexoes(Sistema *s) {
    if (s->user_logado == -1) { puts("  Sem sessão iniciada."); return; }
    Utilizador *u = find_user_by_id(s, s->user_logado);
    printf("  Sugestões de conexão para %s (2.º grau):\n", u->nome);
    grafo_sugerir(&s->grafo, s->user_logado, s->users, s->n_users);
}

/* 
   PERFIL
*/

void ver_perfil(Sistema *s) {
    if (s->user_logado == -1) { puts("  Sem sessão iniciada."); return; }
    Utilizador *u = find_user_by_id(s, s->user_logado);
    int notifs = contar_notifs_nao_lidas(s);

    printf("\n  ===============================================================================================================�\n");
    printf("  **� %-36s│\n", "PERFIL");
    printf("  ================================================================================================================== \n");
    printf("  **� Nome   : %-27s│\n", u->nome);
    printf("  **� Email  : %-27s│\n", u->email);
    printf("  **� Tipo   : %-27s│\n", u->tipo == CANDIDATO ? "Candidato" : "Empresa");
    printf("  **� Area   : %-27s│\n", u->area);
    if (u->bio[0])
    printf("  **� Bio    : %-27s│\n", u->bio);
    if (notifs > 0)
    printf("  **� 🔔 %d notifica��es(ões) n�o lida(s)    **�\n", notifs);
    printf(" ==========================================================================================\n");

    if (u->tipo == CANDIDATO) {
        printf("\n ========= Minhas Candidaturas ======\n");
        listarAVL_por_candidato(s->avl_root, u->id);
    } else {
        printf("\n  ========= Vagas Publicadas =========\n");
        int i;
        for (i = 0; i < u->num_vagas; i++) {
            Vaga *v = find_vaga_by_id(s, u->vagas_ids[i]);
            if (v) printf("    [Vaga #%d] %s (%s) - %s\n",
                          v->id, v->titulo,
                          v->ativa ? "Aberta" : "Fechada",
                          v->data_pub);
        }
    }
}

void editar_perfil(Sistema *s, const char *nova_area, const char *nova_bio) {
    if (s->user_logado == -1) { puts("  Sem sess�o iniciada."); return; }
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (nova_area && nova_area[0])
        strncpy(u->area, nova_area, MAX_STRING - 1);
    if (nova_bio && nova_bio[0])
        strncpy(u->bio, nova_bio, MAX_DESC - 1);
    puts("  ** Perfil actualizado.");
    gravar_users(s);
}

void listar_utilizadores(Sistema *s) {
    int i;
    puts("\n  ====== Utilizadores Registados ======");
    for (i = 0; i < s->n_users; i++) {
        Utilizador *u = &s->users[i];
        printf("  [#%d] %s | %s | %s\n",
               u->id, u->nome,
               u->tipo == CANDIDATO ? "Candidato" : "Empresa",
               u->area);
    }
}

void listar_candidaturas_vaga(Sistema *s, int id_vaga) {
    Utilizador *u = find_user_by_id(s, s->user_logado);
    if (!u || u->tipo != EMPRESA) { puts("  Apenas empresas."); return; }
    Vaga *v = find_vaga_by_id(s, id_vaga);
    if (!v || v->empresa_id != u->id) { puts("  Vaga n�o pertence a esta empresa."); return; }
    printf("  Candidaturas para '%s':\n", v->titulo);
    listarAVL_por_vaga(s->avl_root, id_vaga);
}

#endif /* SISTEMA_H */
