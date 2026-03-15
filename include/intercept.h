#ifndef INTERCEPT_H
#define INTERCEPT_H

#include "geminus.h"

/* modo de interceptacao: imprime PDUs no terminal antes de repassar.
 * permite modificar em tempo real via regras ou modo interativo */

typedef enum {
    INTERCEPT_PASS,     /* repassa sem modificar */
    INTERCEPT_MODIFY,   /* modifica antes de repassar */
    INTERCEPT_DROP,     /* descarta o PDU */
    INTERCEPT_INJECT,   /* injeta PDU adicional */
} AcaoIntercept;

typedef struct {
    uint8_t  busca[PDU_MAX];
    int      busca_len;
    uint8_t  substitui[PDU_MAX];
    int      substitui_len;
    int      apenas_c2p;  /* 1 = so aplica em central->peripheral */
} RegaRewrite;

#define MAX_REGRAS 32

typedef struct {
    RegaRewrite regras[MAX_REGRAS];
    int         num_regras;
    FILE       *pcap;    /* dump em formato pcap-like se -p foi passado */
} ConfigIntercept;

/* carrega regras de um arquivo de texto simples:
 * cada linha: <hex_busca> -> <hex_substitui> */
int intercept_carregar_regras(ConfigIntercept *cfg, const char *arquivo);

/* callback principal — chamado pra cada PDU */
int intercept_callback(PDU *pdu, void *ctx);

/* imprime PDU formatado no terminal */
void intercept_imprimir_pdu(const PDU *pdu);

void intercept_init(ConfigIntercept *cfg);
void intercept_fechar(ConfigIntercept *cfg);

#endif
