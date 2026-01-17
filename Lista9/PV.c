#include <stdio.h>
#include <string.h>

#define KEYLEN 29

/* (1a) */
static void to_upper_inplace(char *s) {
    for (; *s; ++s) {
        if (*s >= 'a' && *s <= 'z') *s = (char)(*s - 'a' + 'A');
    }
}

/* Permitidos: A..Z, ',' , '.' , ' ' */
static int is_allowed(char c) {
    return (c >= 'A' && c <= 'Z') || c == ',' || c == '.' || c == ' ';
}

/* (1b) */
static void filter_keep_first_allowed(const char *in, char *out) {
    int seen[256] = {0};                 
    size_t j = 0;
    for (size_t i = 0; in[i] != '\0'; ++i) {
        unsigned char c = (unsigned char)in[i];
        if (is_allowed((char)c) && !seen[c]) {
            out[j++] = (char)c;
            seen[c] = 1;
        }
    }
    out[j] = '\0';
}

/* (1c) */
static const char ORDER[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ,. ";

static void complete_key(char *key) {
    int seen[256] = {0};
    size_t n = strlen(key);
    for (size_t i = 0; i < n; ++i) seen[(unsigned char)key[i]] = 1;

    for (size_t i = 0; ORDER[i] != '\0' && n < KEYLEN; ++i) {
        unsigned char c = (unsigned char)ORDER[i];
        if (!seen[c]) {
            key[n++] = (char)c;
            seen[c] = 1;
        }
    }
    key[n] = '\0';
}

/*(1)*/
static void build_key(const char *phrase, char *key_out) {
    char buf[4096];
    size_t L = 0;
    while (phrase[L] && L < sizeof(buf)-1) { buf[L] = phrase[L]; L++; }
    buf[L] = '\0';
    to_upper_inplace(buf);

    char uniq[4096];
    filter_keep_first_allowed(buf, uniq);

    complete_key(uniq);

    uniq[KEYLEN] = '\0';
    size_t i = 0; while (uniq[i] && i < KEYLEN) { key_out[i] = uniq[i]; i++; }
    key_out[i] = '\0';
}

/*(2)*/
static int char_value(char c) {
    if (c >= 'A' && c <= 'Z') return (c - 'A') + 1;
    if (c == ',') return 27;
    if (c == '.') return 28;
    if (c == ' ') return 29;
    return 0;
}

static void encrypt_with_key(const char *key, const char *phrase, char *out) {
    size_t idx = 0;            
    size_t j = 0;

    char buf[4096];
    size_t L = 0;
    while (phrase[L] && L < sizeof(buf)-1) { buf[L] = phrase[L]; L++; }
    buf[L] = '\0';
    to_upper_inplace(buf);

    for (size_t i = 0; buf[i] != '\0'; ++i) {
        int v = char_value(buf[i]);
        if (v == 0) continue;               
        idx = (idx + (size_t)v) % KEYLEN;   
        out[j++] = key[idx];                
    }
    out[j] = '\0';
}

/*(3)*/
int main(void) {
    char frase1[4096];
    char frase2[4096];
    char chave[KEYLEN + 1];
    char cifrada[4096];

    if (printf("Digite a frase para gerar a chave:\n"), !fgets(frase1, sizeof(frase1), stdin)) return 0;
    size_t L1 = strlen(frase1);
    if (L1 && frase1[L1-1] == '\n') frase1[L1-1] = '\0';

    build_key(frase1, chave);
    printf("Chave gerada: %s\n", chave);

    if (printf("Digite a frase a ser criptografada:\n"), !fgets(frase2, sizeof(frase2), stdin)) return 0;
    size_t L2 = strlen(frase2);
    if (L2 && frase2[L2-1] == '\n') frase2[L2-1] = '\0';

    encrypt_with_key(chave, frase2, cifrada);
    printf("Criptografada: %s\n", cifrada);

    return 0;
}
