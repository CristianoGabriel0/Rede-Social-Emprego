#ifndef HASH_H
#define HASH_H

#include "types.h"

/* -- funcao de hash (djb2) ----------------------------- */
static unsigned int funcao_hash(const char *email) {
    unsigned long h = 5381;
    int c;
    while ((c = *email++))
        h = ((h << 5) + h) + c;
    return (unsigned int)(h % TAM_HASH);
}

/* -- inicializar tabela -------------------------------- */
void ht_init(HashTable* ht) {
	int i; 
    for (i = 0; i < TAM_HASH; i++){
    	ht->buckets[i] = NULL;
	}
}

/* -- inserir par (email -> user_id) -------------------- */
void ht_inserir(HashTable *ht, const char *email, int user_id) {
    unsigned int idx = funcao_hash(email);
    HashNode *no = (HashNode *)malloc(sizeof(HashNode));
    if (!no) { fputs("  [ERRO] sem memória (ht_inserir)\n", stderr); return; }
    strncpy(no->email, email, MAX_EMAIL - 1);
    no->email[MAX_EMAIL - 1] = '\0';
    no->user_id = user_id;
    no->prox = ht->buckets[idx];
    ht->buckets[idx] = no;
}

/* -- buscar user_id por email; retorna -1 se nao existe - */
int ht_buscar(HashTable *ht, const char *email) {
    unsigned int idx = funcao_hash(email);
    HashNode *cur = ht->buckets[idx];
    while (cur) {
        if (strcmp(cur->email, email) == 0)
            return cur->user_id;
        cur = cur->prox;
    }
    return -1;
}

/* -- libertar memoria ---------------------------------- */
void ht_liberar(HashTable *ht) {
	int i;
    for (i = 0; i < TAM_HASH; i++) {
        HashNode *cur = ht->buckets[i];
        while (cur) {
            HashNode *tmp = cur;
            cur = cur->prox;
            free(tmp);
        }
        ht->buckets[i] = NULL;
    }
}

#endif 
