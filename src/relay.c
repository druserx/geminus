#include "relay.h"
#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/select.h>
#include <errno.h>

static relay_cb g_callback = NULL;
static void    *g_ctx      = NULL;

void relay_set_callback(relay_cb cb, void *ctx) {
    g_callback = cb;
    g_ctx      = ctx;
}

void fila_init(FilaPDU *f) {
    memset(f, 0, sizeof(*f));
    pthread_mutex_init(&f->lock, NULL);
    pthread_cond_init(&f->cond, NULL);
}

int fila_push(FilaPDU *f, const PDU *p) {
    pthread_mutex_lock(&f->lock);
    if (f->total >= FILA_MAX) {
        pthread_mutex_unlock(&f->lock);
        return -1;  /* fila cheia - descarta */
    }
    f->itens[f->fim] = *p;
    f->fim = (f->fim + 1) % FILA_MAX;
    f->total++;
    pthread_cond_signal(&f->cond);
    pthread_mutex_unlock(&f->lock);
    return 0;
}

int fila_pop(FilaPDU *f, PDU *p) {
    pthread_mutex_lock(&f->lock);
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 1;  /* timeout de 1s pra nao travar se a conexao cair */

    while (f->total == 0) {
        int r = pthread_cond_timedwait(&f->cond, &f->lock, &ts);
        if (r == ETIMEDOUT) {
            pthread_mutex_unlock(&f->lock);
            return -1;
        }
    }
    *p = f->itens[f->inicio];
    f->inicio = (f->inicio + 1) % FILA_MAX;
    f->total--;
    pthread_mutex_unlock(&f->lock);
    return 0;
}

/* thread que le do central e coloca na fila pra enviar ao peripheral */
static void *thread_central_reader(void *arg) {
    EstadoRelay *e = (EstadoRelay *)arg;
    uint8_t buf[PDU_MAX];

    while (e->rodando) {
        fd_set fds;
        FD_ZERO(&fds); FD_SET(e->sock_central, &fds);
        struct timeval tv = { .tv_sec = 1 };
        if (select(e->sock_central + 1, &fds, NULL, NULL, &tv) <= 0) continue;

        int r = recv(e->sock_central, buf, sizeof(buf), 0);
        if (r <= 0) {
            fprintf(stderr, Y "[!] central desconectou\n" RST);
            e->rodando = 0;
            break;
        }

        PDU pdu;
        memcpy(pdu.dados, buf, r);
        pdu.len       = r;
        pdu.direcao   = 0;  /* central -> peripheral */

        if (g_callback) {
            if (g_callback(&pdu, g_ctx) != 0) continue;  /* descartado */
        }

        fila_push(&e->fila_c2p, &pdu);
        e->pdus_c2p++;
    }
    return NULL;
}

/* thread que le do peripheral e repassa pro central */
static void *thread_peripheral_reader(void *arg) {
    EstadoRelay *e = (EstadoRelay *)arg;
    uint8_t buf[PDU_MAX];

    while (e->rodando) {
        fd_set fds;
        FD_ZERO(&fds); FD_SET(e->sock_peripheral, &fds);
        struct timeval tv = { .tv_sec = 1 };
        if (select(e->sock_peripheral + 1, &fds, NULL, NULL, &tv) <= 0) continue;

        int r = recv(e->sock_peripheral, buf, sizeof(buf), 0);
        if (r <= 0) {
            fprintf(stderr, Y "[!] peripheral desconectou\n" RST);
            e->rodando = 0;
            break;
        }

        PDU pdu;
        memcpy(pdu.dados, buf, r);
        pdu.len     = r;
        pdu.direcao = 1;  /* peripheral -> central */

        if (g_callback) {
            if (g_callback(&pdu, g_ctx) != 0) continue;
        }

        fila_push(&e->fila_p2c, &pdu);
        e->pdus_p2c++;
    }
    return NULL;
}

/* thread que drena fila_c2p e envia pro peripheral */
static void *thread_central_writer(void *arg) {
    EstadoRelay *e = (EstadoRelay *)arg;
    PDU pdu;

    while (e->rodando) {
        if (fila_pop(&e->fila_c2p, &pdu) != 0) continue;
        send(e->sock_peripheral, pdu.dados, pdu.len, 0);
    }
    return NULL;
}

/* thread que drena fila_p2c e envia pro central */
static void *thread_peripheral_writer(void *arg) {
    EstadoRelay *e = (EstadoRelay *)arg;
    PDU pdu;

    while (e->rodando) {
        if (fila_pop(&e->fila_p2c, &pdu) != 0) continue;
        send(e->sock_central, pdu.dados, pdu.len, 0);
    }
    return NULL;
}

int relay_iniciar(EstadoRelay *estado) {
    fila_init(&estado->fila_c2p);
    fila_init(&estado->fila_p2c);
    estado->rodando    = 1;
    estado->pdus_c2p   = 0;
    estado->pdus_p2c   = 0;

    pthread_t t1, t2, t3, t4;
    pthread_create(&t1, NULL, thread_central_reader,    estado);
    pthread_create(&t2, NULL, thread_peripheral_reader, estado);
    pthread_create(&t3, NULL, thread_central_writer,    estado);
    pthread_create(&t4, NULL, thread_peripheral_writer, estado);

    /* detach — ficam rodando ate estado->rodando = 0 */
    pthread_detach(t1); pthread_detach(t2);
    pthread_detach(t3); pthread_detach(t4);

    printf(G "[+] relay iniciado — 4 threads\n" RST);
    return 0;
}

void relay_parar(EstadoRelay *estado) {
    estado->rodando = 0;
    /* da um tempinho pras threads terminarem antes do cleanup */
    usleep(300000);
}

void relay_imprimir_stats(const EstadoRelay *estado) {
    printf("\r  " DIM "c→p: %ld  p→c: %ld  mod: %ld" RST "   ",
           estado->pdus_c2p, estado->pdus_p2c, estado->pdus_modificados);
    fflush(stdout);
}
