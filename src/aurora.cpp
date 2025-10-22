#include "aurora.h"
#include <string.h>
#include <math.h>
#include <WiFiClient.h>

uint16_t aurora_crc(const uint8_t *cmd, int len) {
    int BccLo = 0xFF;
    int BccHi = 0xFF;
    for (int x = 0; x < len; x++) {
        int c = (int)cmd[x] ^ BccLo;
        int tmp = (c << 4) & 0xFF;
        c = tmp ^ c;
        tmp = (c >> 5) & 0xFF;
        BccLo = BccHi;
        BccHi = c ^ tmp;
        tmp = (c << 3) & 0xFF;
        BccLo = BccLo ^ tmp;
        tmp = (c >> 4) & 0xFF;
        BccLo = BccLo ^ tmp;
    }
    int CRC_L = (-(BccLo) - 1) & 0xFF;
    int CRC_H = (-(BccHi) - 1) & 0xFF;
    return (uint16_t)(((CRC_H << 8) & 0xFF00) | (CRC_L & 0xFF));
}

bool aurora_check_crc(const uint8_t *rx) {
    uint8_t rx_crc[2] = { rx[6], rx[7] };
    uint16_t my = aurora_crc(rx, 6);
    uint8_t my_crc[2] = { (uint8_t)(my & 0xFF), (uint8_t)((my >> 8) & 0xFF) };
    return rx_crc[0] == my_crc[0] && rx_crc[1] == my_crc[1];
}

double aurora_dsp_value(const uint8_t *hex) {
    int v = (hex[2] << 24) + (hex[3] << 16) + (hex[4] << 8) + hex[5];
    int x = (v & ((1 << 23) - 1)) + (1 << 23) * ((v >> 31) | 1);
    int exp = ((v >> 23) & 0xFF) - 127;
    return (double)x * pow(2.0, (double)exp - 23.0);
}

bool aurora_query_batch(aurora_reply_t *out_map, const uint8_t **keys, const uint8_t **cmds, int count,
                        const char *remote_ip, uint16_t remote_port) {
    const int max_attempts = 2;  // Ridotto da 5 a 2 per evitare timeout lunghi
    const int connect_timeout = 3000;  // 3 secondi timeout di connessione
    const int read_timeout = 2000;     // 2 secondi timeout di lettura

    for (int attempt = 0; attempt < max_attempts; attempt++) {
        WiFiClient client;
        client.setTimeout(connect_timeout);

        Serial.printf("Tentativo %d: connessione a %s:%d\n", attempt + 1, remote_ip, remote_port);

        if (!client.connect(remote_ip, remote_port)) {
            Serial.printf("Connessione fallita, tentativo %d\n", attempt + 1);
            delay(500);  // Delay fisso invece di esponenziale
            continue;
        }

        Serial.println("Connesso all'inverter");
        bool ok = true;

        for (int i = 0; i < count; i++) {
            uint8_t tx[8];
            memcpy(tx, cmds[i], 6);
            uint16_t c = aurora_crc(cmds[i], 6);
            tx[6] = (uint8_t)(c & 0xFF);
            tx[7] = (uint8_t)((c >> 8) & 0xFF);

            if (client.write(tx, 8) != 8) {
                Serial.printf("Errore invio comando %d\n", i);
                ok = false;
                break;
            }

            uint8_t rx[8];
            int got = 0;
            unsigned long start_time = millis();

            while (got < 8 && (millis() - start_time) < read_timeout) {
                if (!client.connected()) {
                    Serial.printf("Connessione persa durante lettura comando %d\n", i);
                    ok = false;
                    break;
                }
                int r = client.read(rx + got, 8 - got);
                if (r > 0) {
                    got += r;
                } else {
                    delay(10);
                }
            }

            if (!ok || got != 8) {
                Serial.printf("Timeout lettura comando %d (ricevuti %d/8 bytes)\n", i, got);
                ok = false;
                break;
            }

            if (!aurora_check_crc(rx)) {
                Serial.printf("CRC errato per comando %d\n", i);
                ok = false;
                break;
            }

            memcpy(out_map[i].data, rx, 6);
            out_map[i].ok = true;
        }

        client.stop();

        if (ok) {
            Serial.println("Comunicazione con inverter completata con successo");
            return true;
        }

        Serial.printf("Tentativo %d fallito\n", attempt + 1);
        delay(500);
    }

    Serial.println("Tutti i tentativi di comunicazione con l'inverter sono falliti");
    return false;
}
