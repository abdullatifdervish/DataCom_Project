#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "protocol.h"
#include "utils.c" // Algoritmaları dahil ediyoruz

// Windows ve Linux/Mac arasındaki soket farklarını gideren ayarlar
#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib") // Visual Studio için
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
#endif

void init_sockets() {
    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
            printf("Winsock baslatilamadi. Hata kodu: %d\n", WSAGetLastError());
            exit(1);
        }
    #endif
}

void close_socket(SOCKET s) {
    #ifdef _WIN32
        closesocket(s);
        WSACleanup();
    #else
        close(s);
    #endif
}

int main() {
    init_sockets(); // Windows için gerekli başlatma

    SOCKET sock = 0;
    struct sockaddr_in serv_addr;
    char message[100];
    char packet[MAX_BUFFER];

    // 1. Soket Oluşturma
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("\nSoket olusturma hatasi \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT_SERVER); // protocol.h'den 8080 portu
    
    // IP Adresi Ayarlama (Localhost: 127.0.0.1)
    #ifdef _WIN32
        serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    #else
        inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);
    #endif

    // 2. Server'a Bağlanma Denemesi
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nBaglanti Hatasi! (Server acik mi?)\n");
        return -1;
    }



    // 3. Kullanıcıdan Veri Al
    printf("Gonderilecek Mesaji Girin: ");
    fgets(message, 100, stdin);
    message[strcspn(message, "\n")] = 0; // Enter karakterini temizle

    // Kullanıcıya Yöntem Seçtir
    int secim;
    printf("Hata Kontrol Yontemi Secin:\n");
    printf("1. CRC-16\n");
    printf("2. Parity Bit (Even)\n");
    printf("3. 2D Parity (Matris)\n");
    printf("4. Hamming Kodu\n");
    printf("Seciminiz : ");
    scanf("%d", &secim);

    // 4. Seçime Göre Paketi Oluştur
    if (secim == 2) {
        // PARITY YÖNTEMİ
        int parity_bit = calculate_parity(message);
        // Paket Formatı: DATA|PARITY|0 veya DATA|PARITY|1
        sprintf(packet, "%s|PARITY|%d", message, parity_bit);
    } 
    else if (secim == 3) {
        // --- 2D PARITY  ---
        // Hem Satır (Parity Bit) hem Sütun (LRC) bilgisini birleştiriyoruz.
        // Format: DATA|2DPARITY|SatırParity-SütunParityHex
        
        int row_parity = calculate_parity(message);
        uint8_t col_parity = calculate_column_parity(message);
        
        sprintf(packet, "%s|2DPARITY|%d-%X", message, row_parity, col_parity);
    }
    else if (secim == 4) {
        // --- HAMMING KODU (YENİ) ---
        char hamming_code[MAX_BUFFER];
        calculate_hamming_string(message, hamming_code);
        
        // Paket: DATA|HAMMING|KOD_STRINGI
        sprintf(packet, "%s|HAMMING|%s", message, hamming_code);
    }
  
    else {
        // Varsayılan: CRC-16
        uint16_t crc = calculate_crc16(message, strlen(message));
        sprintf(packet, "%s|CRC16|%X", message, crc);
    }
    
    printf("\n[Client 1] Paket Hazirlandi: %s\n", packet);


    // 5. Gönder
    send(sock, packet, strlen(packet), 0);
    printf("[Client 1] Paket Server'a Gonderildi.\n");

    close_socket(sock);
    return 0;
}