#include "intercept.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

void intercept_init(ConfigIntercept *cfg) {
    memset(cfg, 0, sizeof(*cfg));
}

/* converte string hex "AABBCC" pra bytes */
static int hex_para_bytes(const char *hex, uint8_t *out, int max) {
    int len = 0;
    while (*hex && *(hex+1) && len < max) {
        char byte_str[3] = { hex[0], hex[1], 0 };
        out[len++] = (uint8_t)strtol(byte_str, NULL, 16);
        hex += 2;
        while (*hex == ' ') hex++;
    }
    return len;
}

int intercept_carregar_regras(ConfigIntercept *cfg, const char *arquivo) {
    FILE *f = fopen(arquivo, "r");
    if (!f) { perror(arquivo); return -1; }

    char linha[512];
    cfg->num_regras = 0;

    while (fgets(linha, sizeof(linha), f) && cfg->num_regras < MAX_REGRAS) {
        /* formato: AABBCC -> DDEEFF  (hexadecimal, sem 0x) */
        if (linha[0] == '#' || linha[0] == '\n') continue;

        char *sep = strstr(linha, "->");
        if (!sep) continue;

        *sep = '\0';
        char *busca_str = linha;
        char *subs_str  = sep + 2;

        /* remove espacos no inicio/fim */
        while (*busca_str == ' ') busca_str++;
        while (*subs_str  == ' ') subs_str++;

        RegaRewrite *r = &cfg->regras[cfg->num_regras];
        r->busca_len     = hex_para_bytes(busca_str, r->busca,     PDU_MAX);
        r->substitui_len = hex_para_bytes(subs_str,  r->substitui, PDU_MAX);

        if (r->busca_len > 0) {
            printf("[*] regra %d: %d bytes -> %d bytes\n",
                   cfg->num_regras, r->busca_len, r->substitui_len);
            cfg->num_regras++;
        }
    }

    fclose(f);
    printf("[*] %d regra(s) carregada(s)\n", cfg->num_regras);
    return cfg->num_regras;
}

void intercept_imprimir_pdu(const PDU *pdu) {
    /* cabecalho minimo: opcode ATT no byte 0 */
    static const char *att_opcodes[] = {
        [0x01]="ERROR",   [0x02]="MTU_REQ", [0x03]="MTU_RSP",
        [0x04]="FIND_INFO_REQ", [0x05]="FIND_INFO_RSP",
        [0x08]="RD_BY_TYPE_REQ", [0x09]="RD_BY_TYPE_RSP",
        [0x0A]="READ_REQ", [0x0B]="READ_RSP",
        [0x10]="RD_BY_GRP_REQ", [0x11]="RD_BY_GRP_RSP",
        [0x12]="WRITE_REQ", [0x13]="WRITE_RSP",
        [0x16]="PREP_WR_REQ", [0x52]="WRITE_CMD",
    };

    uint8_t op = pdu->dados[0];
    const char *dir = pdu->direcao ? C "P→C" RST : Y "C→P" RST;
    const char *nome_op = (op < sizeof(att_opcodes)/sizeof(att_opcodes[0]) && att_opcodes[op])
                          ? att_opcodes[op] : "?";

    printf("  [%s]  op=0x%02x %-14s  %d bytes  [", dir, op, nome_op, pdu->len);
    int mostrar = pdu->len > 16 ? 16 : pdu->len;
    for (int i = 0; i < mostrar; i++)
        printf("%02x", pdu->dados[i]);
    if (pdu->len > 16) printf("...");
    printf("]\n");
}

int intercept_callback(PDU *pdu, void *ctx) {
    ConfigIntercept *cfg = (ConfigIntercept *)ctx;

    intercept_imprimir_pdu(pdu);

    /* tenta aplicar regras de rewrite */
    for (int i = 0; i < cfg->num_regras; i++) {
        RegaRewrite *r = &cfg->regras[i];
        if (r->apenas_c2p && pdu->direcao != 0) continue;

        /* busca o pattern no payload */
        if (pdu->len < r->busca_len) continue;

        for (int j = 0; j <= pdu->len - r->busca_len; j++) {
            if (memcmp(pdu->dados + j, r->busca, r->busca_len) == 0) {
                /* encontrou — substitui in-place */
                int novo_len = pdu->len - r->busca_len + r->substitui_len;
                if (novo_len > PDU_MAX) break;

                /* move o resto do buffer */
                memmove(pdu->dados + j + r->substitui_len,
                        pdu->dados + j + r->busca_len,
                        pdu->len - j - r->busca_len);
                memcpy(pdu->dados + j, r->substitui, r->substitui_len);
                pdu->len = novo_len;

                printf("  " G "[rewrite]" RST " regra %d aplicada\n", i);
                break;
            }
        }
    }

    /* dump pcap se configurado */
    if (cfg->pcap) {
        /* formato simplificado: timestamp(8) + direcao(1) + len(2) + dados */
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        fwrite(&ts.tv_sec,    8, 1, cfg->pcap);
        fwrite(&pdu->direcao, 1, 1, cfg->pcap);
        uint16_t l = (uint16_t)pdu->len;
        fwrite(&l,            2, 1, cfg->pcap);
        fwrite(pdu->dados, pdu->len, 1, cfg->pcap);
        fflush(cfg->pcap);
    }

    return 0;  /* repassa sempre, mesmo apos rewrite */
}

void intercept_fechar(ConfigIntercept *cfg) {
    if (cfg->pcap) fclose(cfg->pcap);
}
