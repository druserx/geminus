#ifndef ANUNCIO_H
#define ANUNCIO_H

#include "geminus.h"
#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>

/* le as informacoes de anuncio (advertising data) do dispositivo alvo
 * via scan passivo no hci_central. preenche adv_data/adv_len e scan_rsp/scan_rsp_len */
int anuncio_capturar(int hci_dev, const uint8_t addr[6],
                     uint8_t *adv_data, int *adv_len,
                     uint8_t *scan_rsp, int *scan_rsp_len,
                     int timeout_s);

/* configura o hci_peripheral pra anunciar exatamente os mesmos dados
 * que o dispositivo real, mas com endereco diferente (ou o mesmo se
 * o hardware permitir spoofar BD_ADDR) */
int anuncio_iniciar(int hci_dev,
                    const uint8_t *adv_data, int adv_len,
                    const uint8_t *scan_rsp, int scan_rsp_len,
                    const uint8_t addr_clone[6]);

int anuncio_parar(int hci_dev);

/* aguarda uma conexao de entrada no hci_peripheral.
 * retorna fd do socket aceito ou -1 */
int anuncio_aguardar_conexao(int hci_dev, int timeout_s);

#endif
