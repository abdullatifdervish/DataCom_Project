#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h> // uint16_t gibi tipler için gerekli

// --- AYARLAR ---
#define PORT_SERVER 8080   // Client 1'in bağlanacağı port
#define PORT_CLIENT2 9090  // Server'ın Client 2'ye bağlanacağı port
#define MAX_BUFFER 1024    // Maksimum veri boyutu

// --- FONKSİYON PROTOTİPLERİ (İmza) ---

// 1. Parity Hesaplayıcı (Even Parity)
// Veriyi alır, 1 dönerse (tek) sonuna 1 ekleriz, 0 dönerse 0 ekleriz.
int calculate_parity(const char* data);

// 2. CRC-16 Hesaplayıcı
// Veriyi alır, 16 bitlik (hex 4 hane) bir kontrol değeri üretir.
uint16_t calculate_crc16(const char* data, int length);

// 3. Paket Ayrıştırıcı Yardımcı Fonksiyon
// Gelen "DATA|METHOD|HASH" verisini parçalar.
void parse_packet(char* packet, char* data_out, char* method_out, char* ctrl_out);
void calculate_hamming_string(const char* data, char* output);
uint8_t calculate_column_parity(const char* data);

#endif