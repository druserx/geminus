#ifndef GEMINUS_H
#define GEMINUS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>

#define GEMINUS_VERSAO  "0.3.1"

/* dois adaptadores HCI: um faz de central (conecta no alvo),
 * outro faz de peripheral (anuncia pro cliente legitimo conectar) */
#define HCI_CENTRAL     0   /* hci0 - conecta no dispositivo real */
#define HCI_PERIPHERAL  1   /* hci1 - anuncia como clone do dispositivo */

#define ATT_CID         0x0004
#define ATT_MAX_MTU     512
#define ATT_DEFAULT_MTU 23

/* tamanho maximo de um PDU ATT que vamos repassar */
#define PDU_MAX         ATT_MAX_MTU

/* fila de PDUs entre as duas threads */
#define FILA_MAX        128

typedef struct {
    uint8_t dados[PDU_MAX];
    int     len;
    int     direcao;  /* 0 = central->peripheral, 1 = peripheral->central */
} PDU;

typedef struct {
    PDU     itens[FILA_MAX];
    int     inicio;
    int     fim;
    int     total;
    pthread_mutex_t lock;
    pthread_cond_t  cond;
} FilaPDU;

/* estado global do relay */
typedef struct {
    int     sock_central;    /* fd conectado no dispositivo real */
    int     sock_peripheral; /* fd aceitando conexao do cliente */
    int     hci_central;
    int     hci_peripheral;
    uint8_t addr_alvo[6];    /* endereco BD_ADDR do dispositivo real */
    uint8_t addr_clone[6];   /* endereco que o peripheral vai anunciar */
    uint16_t mtu;
    int     rodando;
    int     interceptar;     /* 1 = modo interceptacao, 0 = relay puro */
    FilaPDU fila_c2p;        /* central para peripheral */
    FilaPDU fila_p2c;        /* peripheral para central */
    /* estatisticas */
    long    pdus_c2p;
    long    pdus_p2c;
    long    pdus_modificados;
} EstadoRelay;

#define R    "\033[31m"
#define G    "\033[32m"
#define Y    "\033[33m"
#define C    "\033[36m"
#define B    "\033[34m"
#define BOLD "\033[1m"
#define DIM  "\033[2m"
#define RST  "\033[0m"

#endif
