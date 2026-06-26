#include "sistema.h"
#include<locale.h>

/*  leitura segura de linha */
static void ler_linha(const char *prompt, char *buf, int sz) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, sz, stdin)) buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';
}

static int ler_int(const char *prompt) {
    char tmp[32];
    ler_linha(prompt, tmp, sizeof(tmp));
    return atoi(tmp);
}

/* 
   Menus
 */

static void menu_candidato(Sistema *s) {
    int op;
    char buf1[MAX_AREA];
    do {
        Utilizador *u = find_user_by_id(s, s->user_logado);
        printf("\n  ========= MENU CANDIDATO [%s] =========—\n", u ? u->nome : "?");
        puts("  ====== 1. Ver perfil            ======");
        puts("  ====== 2. Listar vagas          ======");
        puts("  ====== 3. Pesquisar vagas por Areas ======");
        puts("  ====== 4. Candidatar a vaga       ======");
        puts("  ====== 5. Ver conexões            ======");
        puts("  ====== 6. Adicionar conexão       ======");
        puts("  ====== 7. Sugestões de conexão   ======");
        puts("  ====== 0. Logout                  ======");
        puts("  ================================================");
        op = ler_int("  Opção: ");

        switch (op) {
        case 1: ver_perfil(s); break;
        case 2: puts("  Vagas disponiveis:"); listar_vagas(s, NULL); break;
        case 3:
            ler_linha("  Area a pesquisar: ", buf1, sizeof(buf1));
            listar_vagas(s, buf1);
            break;
        case 4: {
            int vid = ler_int("  ID da vaga: ");
            candidatar(s, vid);
            break;
        }
        case 5: ver_conexoes(s); break;
        case 6: {
            int uid = ler_int("  ID do utilizador: ");
            adicionar_conexao(s, uid);
            break;
        }
        case 7: sugerir_conexoes(s); break;
        case 0: logout(s); break;
        default: puts("  Opção invalida.");
        }
    } while (op != 0 && s->user_logado != -1);
}

static void menu_empresa(Sistema *s) {
    int op;
    char t[MAX_NOME], d[MAX_DESC], l[MAX_LOCAL], a[MAX_AREA];
    do {
        Utilizador *u = find_user_by_id(s, s->user_logado);
        printf("\n  ====== MENU EMPRESA [%s]======—\n", u ? u->nome : "?");
        puts("  === 1. Ver perfil              ===    ");
        puts("  === 2. Publicar vaga            ===   ");
        puts("  === 3. Listar candidaturas de vaga ===");
        puts("  === 4. Atualizar estado candidatura ===");
        puts("  === 5. Ver conexões                ===");
        puts("  === 6. Adicionar conexão          ===");
        puts("  === 7. SugestÃµes de conexão      ===");
        puts("  === 0. Logout                      ===");
        puts("  ======================================================");
        op = ler_int("  Opção: ");

        switch (op) {
        case 1: ver_perfil(s); break;
        case 2:
            ler_linha("  Título: ",    t, sizeof(t));
            ler_linha("  Descrição: ", d, sizeof(d));
            ler_linha("  Local: ",     l, sizeof(l));
            ler_linha("  Área: ",      a, sizeof(a));
            publicar_vaga(s, t, d, l, a);
            break;
        case 3: {
            int vid = ler_int("  ID da vaga: ");
            listar_candidaturas_vaga(s, vid);
            break;
        }
        case 4: {
            int cid = ler_int("  ID da candidatura: ");
            puts("  1 = Aceitar   2 = Rejeitar");
            int est = ler_int("  Escolha: ");
            atualizar_candidatura(s, cid, est == 1 ? ACEITE : REJEITADO);
            break;
        }
        case 5: ver_conexoes(s); break;
        case 6: {
            int uid = ler_int("  ID do utilizador: ");
            adicionar_conexao(s, uid);
            break;
        }
        case 7: sugerir_conexoes(s); break;
        case 0: logout(s); break;
        default: puts("  OpÃ§Ã£o invÃ¡lida.");
        }
    } while (op != 0 && s->user_logado != -1);
}

static void menu_login(Sistema *s) {
    int op;
    char email[MAX_EMAIL], senha[MAX_PASS],
         nome[MAX_NOME],   area[MAX_AREA], bio[MAX_DESC];
    do {
        puts("\n  ========= REDE DE EMPREGO =========—");
        puts("  ====== 1. Login              ======");
        puts("  ====== 2. Registar candidato  ======");
        puts("  ====== 3. Registar empresa    ======");
        puts("  ====== 0. Sair                ======");
        puts("  ==========================================");
        op = ler_int("  Opção: ");

        switch (op) {
        case 1:
            ler_linha("  Email: ", email, sizeof(email));
            ler_linha("  Senha: ", senha, sizeof(senha));
            if (login(s, email, senha)) {
                Utilizador *u = find_user_by_id(s, s->user_logado);
                if (u->tipo == CANDIDATO) menu_candidato(s);
                else                      menu_empresa(s);
            }
            break;
        case 2:
            ler_linha("  Nome: ",              nome,  sizeof(nome));
            ler_linha("  Email: ",             email, sizeof(email));
            ler_linha("  Senha: ",             senha, sizeof(senha));
            ler_linha("  Area de interesse: ", area,  sizeof(area));
            ler_linha("  Bio / Resumo: ",       bio,   sizeof(bio));
            registar (s, nome, email, senha, CANDIDATO, area, bio);
            break;
        case 3:
            ler_linha("  Nome da empresa: ", nome,  sizeof(nome));
            ler_linha("  Email: ",           email, sizeof(email));
            ler_linha("  Senha: ",           senha, sizeof(senha));
            ler_linha("  Setor: ",           area,  sizeof(area));
             ler_linha("  Sobre a empresa: ",    bio,   sizeof(bio));
            registar(s, nome, email, senha, EMPRESA, area, bio);
            break;
        case 0: puts("  Atenção logo!"); break;
        default: puts("  Opção Inválida.");
        }
    } while (op != 0);
}

/* dados de demonstrasâo  */
static void seed(Sistema *s) {
    registar(s, "Ana Silva",      "ana@mail.com",   "123", CANDIDATO, "Tecnologia", "Engenheira de software com 3 anos de experiência.");
    registar(s, "Bruno Costa",    "bruno@mail.com", "123", CANDIDATO, "Marketing", "Especialista em marketing digital e redes sociais.");
    registar(s, "Tech Lda",       "tech@tech.ao",   "abc", EMPRESA,   "Software", "Empresa líder  em soluções de software em Angola.");
    registar(s, "Banco Nacional", "banco@bn.ao",    "abc", EMPRESA,   "Finanças",  "Analista financeiro senior.");

    /* Tech Lda publica vagas */
    s->user_logado = 2;
    publicar_vaga(s, "Eng. Software",  "Dev backend C/Python", "Luanda", "Tecnologia");
    publicar_vaga(s, "Analista Dados", "BI e relatorios",      "Luanda", "Dados");

    /* Banco Nacional publica vaga */
    s->user_logado = 3;
    publicar_vaga(s, "Analista Financeiro", "Gestâo de risco", "Luanda", "Finanças");

    /* Ana candidata-se */
    s->user_logado = 0;
    candidatar(s, 0);
    candidatar(s, 1);

    /* Bruno candidata-se */
    s->user_logado = 1;
    candidatar(s, 2);

    /* conexÃµes */
    adicionar_conexao(s, 0);   /* Bruno â†’ Ana */
    s->user_logado = 0;
    adicionar_conexao(s, 2);   /* Ana â†’ Tech */

    s->user_logado = -1;
    puts("\n  [Dados de demonstração carregados]\n");
}

/*  ponto de entrada  */

    int main(void) {
    // Aloca memória dinamicamente para evitar o estouro da Stack
    Sistema *s = (Sistema *)malloc(sizeof(Sistema));
    if (s == NULL) {
        printf("Erro ao alocar memória para o sistema.\n");
        return 1;
    }

    sistema_init(s);      // Agora passa 's' diretamente (já é um ponteiro)
    seed(s);
    menu_login(s);
    sistema_destroy(s);
     setlocale(LC_ALL, "Portuguese"); 
    free(s);              // Liberta a memória no fim
    return 0;
}
