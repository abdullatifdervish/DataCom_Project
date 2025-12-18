#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "protocol.h"
#include "utils.c" // Algoritmaları dahil ediyoruz

// Windows ve Linux/Mac arasındaki soket farklarını gideren ayarlar
#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

void init_sockets() {
    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
            printf("Winsock baslatilamadi.\n");
            exit(1);
        }
    #endif
}

void cleanup_sockets() {
    #ifdef _WIN32
        WSACleanup();
    #endif
}

int main() {
    init_sockets();
    
    SOCKET server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[MAX_BUFFER] = {0};

    // 1. Soket Oluştur
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        perror("Soket olusturma hatasi");
        return 1;
    }

    // 2. Ayarlar (Port 9090 - protocol.h'den gelir)
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT_CLIENT2);

    // 3. Bind (Bağla)
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
        perror("Bind hatasi (Port kullanimda olabilir)");
        return 1;
    }

    // 4. Listen (Dinle)
    if (listen(server_fd, 3) < 0) {
        perror("Listen hatasi");
        return 1;
    }

    printf("[Client 2] Veri bekleniyor (Port: %d)...\n", PORT_CLIENT2);

    // 5. Accept (Server'dan bağlantı kabul et)
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) == INVALID_SOCKET) {
        perror("Accept hatasi");
        return 1;
    }

    // 6. Veriyi Al
    int valread = recv(new_socket, buffer, MAX_BUFFER, 0);
    if (valread > 0) {
        buffer[valread] = '\0'; // String sonunu kapat
        
        // Paket Ayrıştırma Değişkenleri
        char data_part[MAX_BUFFER];
        char method_part[50];
        char ctrl_part[50];
        
        // Paketi Parçala: "VERI|YONTEM|KONTROL"
        parse_packet(buffer, data_part, method_part, ctrl_part);
        
        printf("\n------------------------------------------------\n");
        printf("GELEN PAKET DETAYLARI:\n");
        printf("  Veri (Data)       : %s\n", data_part);
        printf("  Yontem (Method)   : %s\n", method_part);
        printf("  Gelen Kontrol     : %s\n", ctrl_part);
        printf("------------------------------------------------\n");
        
        int is_correct = 0; // 0: Yanlış, 1: Doğru

        // --- KARAR MEKANİZMASI ---
        
        if (strcmp(method_part, "CRC16") == 0) {
            // Yöntem CRC-16 ise:
            // Gelen hex string'i (örn: "8F") sayıya çevir
            uint16_t received_crc = (uint16_t)strtol(ctrl_part, NULL, 16);
            
            // Veri üzerinden yeniden hesapla
            uint16_t calculated_crc = calculate_crc16(data_part, strlen(data_part));
            
            printf("  Hesaplanan CRC    : %X\n", calculated_crc);
            
            if (received_crc == calculated_crc) is_correct = 1;
        } 
        else if (strcmp(method_part, "PARITY") == 0) {
            // Yöntem PARITY ise:
            // Gelen string'i (örn: "1") tamsayıya çevir
            int received_parity = atoi(ctrl_part);
            
            // Veri üzerinden yeniden hesapla
            int calculated_parity = calculate_parity(data_part);
            
            printf("  Hesaplanan Parity : %d\n", calculated_parity);
            
            if (received_parity == calculated_parity) is_correct = 1;
        }
        else if (strcmp(method_part, "2DPARITY") == 0) {
            
            // Gelen format: "1-3F" (Satır-Sütun)
            // Bunu parçalamamız lazım "-" işaretinden
            
            int received_row_p = 0;
            int received_col_p = 0;
            
            char *row_ptr = strtok(ctrl_part, "-");
            char *col_ptr = strtok(NULL, "-");
            
            if (row_ptr && col_ptr) {
                received_row_p = atoi(row_ptr);
                received_col_p = (int)strtol(col_ptr, NULL, 16);
            }

            // Yeniden Hesapla
            int calc_row_p = calculate_parity(data_part);
            int calc_col_p = calculate_column_parity(data_part);
            
            printf("  Gelen -> Row: %d, Col: %X\n", received_row_p, received_col_p);
            printf("  Hesap -> Row: %d, Col: %X\n", calc_row_p, calc_col_p);

            // Hem satır hem sütun tutmalı
            if (received_row_p == calc_row_p && received_col_p == calc_col_p) {
                is_correct = 1;
            }
        }
        else if (strcmp(method_part, "HAMMING") == 0) {
            // --- HAMMING KONTROLÜ ---
            char calculated_hamming[MAX_BUFFER];
            
            // Gelen veri için biz de hesaplıyoruz
            calculate_hamming_string(data_part, calculated_hamming);
            
            printf("  Gelen Hamming Kod : %s\n", ctrl_part);
            printf("  Hesap Hamming Kod : %s\n", calculated_hamming);

            // String karşılaştırması
            if (strcmp(ctrl_part, calculated_hamming) == 0) {
                is_correct = 1;
            }
        }

        
        else {
            printf("HATA: Bilinmeyen Yontem (%s)\n", method_part);
        }

        // --- SONUÇ YAZDIRMA ---
        printf("------------------------------------------------\n");
        if (is_correct) {
            printf("SONUC: [ VERI DOGRU (DATA CORRECT) ]\n");
        } else {
            printf("SONUC: [ VERI BOZUK (DATA CORRUPTED) ]\n");
        }
        printf("------------------------------------------------\n");
    }

    // Temizlik
    closesocket(new_socket);
    closesocket(server_fd);
    cleanup_sockets();
    return 0;
}