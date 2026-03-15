#ifndef RELAY_H
#define RELAY_H

#include "geminus.h"

/* inicializa filas e inicia as duas threads de relay */
int  relay_iniciar(EstadoRelay *estado);
void relay_parar(EstadoRelay *estado);

/* callback chamado pra cada PDU interceptado.
 * pode modificar dados[] e len antes de repassar.
 * retorna 0 pra repassar, 1 pra descartar */
typedef int (*relay_cb)(PDU *pdu, void *ctx);

void relay_set_callback(relay_cb cb, void *ctx);

/* estatisticas em tempo real */
void relay_imprimir_stats(const EstadoRelay *estado);

/* fila */
void fila_init(FilaPDU *f);
int  fila_push(FilaPDU *f, const PDU *p);
int  fila_pop(FilaPDU *f, PDU *p);

#endif
