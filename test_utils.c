#include <stdio.h>
#include "protocol.h"
#include "utils.c" // Doğrudan dahil ediyoruz ki derleme kolay olsun

int main() {
    char mesaj[] = "HELLO";
    
    // Test 1: Parity
    int p = calculate_parity(mesaj);
    printf("Mesaj: %s\n", mesaj);
    printf("Parity Sonucu (1 ise Tek, 0 ise Cift): %d\n", p);
    
    // Test 2: CRC16
    uint16_t crc = calculate_crc16(mesaj, strlen(mesaj));
    printf("CRC16 Sonucu (Hex): %X\n", crc);
    
    // Test 3: Parse
    char paket[] = "HELLO|CRC16|ABCD";
    char d[50], m[50], c[50];
    parse_packet(paket, d, m, c);
    printf("Pars Edilen -> Veri: %s, Metod: %s, Hash: %s\n", d, m, c);

    return 0;
}