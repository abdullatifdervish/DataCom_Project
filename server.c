#ifdef _WIN32
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>   // Rastgelelik için
#include "protocol.h"
#include "utils.c"  // Algoritmaları ve ayrıştırıcıyı dahil ediyoruz

// Windows ve Linux/Mac soket uyumluluğu
#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <sys/types.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif
#endif

// Windows başlatma fonksiyonları
void init_sockets() {
    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
            printf("Winsock baslatilamadi. Hata kodu: %d\n", WSAGetLastError());
            exit(1);
        }
    #endif
}

void cleanup_sockets() {
    #ifdef _WIN32
        WSACleanup();
    #endif
}

// --- VERİ BOZMA FONKSİYONU ---
void corrupt_data(char* data_part) {
    int len = strlen(data_part);
    if (len == 0) return;

    // 1. Rastgele bir karakterin indeksi seçilir
    int index = rand() % len;
    
    // 2. O karakterin rastgele bir biti ters çevrilir (bit flip)
    char original = data_part[index];
    // 1 << (rand() % 8) -> 00000001'den 10000000'a kadar bir maske oluşturur
    // XOR (^) işlemi biti ters çevirir.
    data_part[index] = data_part[index] ^ (1 << (rand() % 8));
    
    printf("\n--- BOZULMA GERCEKLESTI ---\n");
    printf("Orijinal Karakter: '%c' (Index: %d)\n", original, index);
    printf("Bozulmus Karakter: '%c'\n", data_part[index]);
    printf("--------------------------\n");
}


int main() {
    init_sockets();
    srand(time(NULL)); // Rastgele sayı üretecini başlat

    SOCKET server_fd, client_sock;
    struct sockaddr_in client1_addr, client2_addr;
    int addrlen = sizeof(client1_addr);
    char buffer[MAX_BUFFER] = {0};

    // --- 1. CLIENT 1'i DİNLEME (Server Rolü) ---

    // Server soketini oluştur
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        perror("Server soket olusturma hatasi");
        cleanup_sockets();
        return 1;
    }

    client1_addr.sin_family = AF_INET;
    client1_addr.sin_addr.s_addr = INADDR_ANY; // Herhangi bir IP'den dinle
    client1_addr.sin_port = htons(PORT_SERVER); // 8080

    // Soketi porta bağla
    if (bind(server_fd, (struct sockaddr *)&client1_addr, sizeof(client1_addr)) == SOCKET_ERROR) {
        perror("Server bind hatasi");
        closesocket(server_fd);
        cleanup_sockets();
        return 1;
    }

    // Dinlemeye başla
    if (listen(server_fd, 3) < 0) {
        perror("Server listen hatasi");
        closesocket(server_fd);
        cleanup_sockets();
        return 1;
    }
    
    printf("[Server] Client 1'i dinliyor (Port: %d)...\n", PORT_SERVER);

    // Client 1 bağlantısını kabul et
    if ((client_sock = accept(server_fd, (struct sockaddr *)&client1_addr, (socklen_t*)&addrlen)) == INVALID_SOCKET) {
        perror("Server accept hatasi");
        closesocket(server_fd);
        cleanup_sockets();
        return 1;
    }
    printf("[Server] Client 1 baglandi.\n");

    // Veri Al
    int valread = recv(client_sock, buffer, MAX_BUFFER, 0);
    if (valread <= 0) {
        printf("[Server] Client 1'den veri alinamadi.\n");
        closesocket(client_sock);
        closesocket(server_fd);
        cleanup_sockets();
        return 1;
    }
    buffer[valread] = '\0'; // String sonunu ekle
    printf("[Server] Client 1'den Gelen Paket: %s\n", buffer);
    
    // Client 1 bağlantısını kapat
    closesocket(client_sock);

    // --- 2. VERİ BOZMA VE CLIENT 2'ye HAZIRLIK ---

    char data_part[MAX_BUFFER], method_part[50], ctrl_part[50];
    // Paketi parçala (data_part, method_part, ctrl_part)
    parse_packet(buffer, data_part, method_part, ctrl_part);

    // %50 ihtimalle veriyi boz
    if (rand() % 2 == 0) { 
        printf("\n[Server] Bozma sansi geldi (50/50).\n");
        corrupt_data(data_part);
    } else {
        printf("\n[Server] Veri bozulmadi (sansli!)\n");
    }

    // Bozulan/Bozulmayan veriyi tekrar paketle
    char final_packet[MAX_BUFFER];
    sprintf(final_packet, "%s|%s|%s", data_part, method_part, ctrl_part);
    printf("[Server] Client 2'ye Gonderilecek Paket: %s\n", final_packet);

    // --- 3. CLIENT 2'YE GÖNDERME (Client Rolü) ---
    
    SOCKET client2_sock = 0;
    if ((client2_sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        perror("Client 2 soket olusturma hatasi");
        closesocket(server_fd);
        cleanup_sockets();
        return 1;
    }

    client2_addr.sin_family = AF_INET;
    client2_addr.sin_port = htons(PORT_CLIENT2); // 9090
    
    #ifdef _WIN32
        client2_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    #else
        inet_pton(AF_INET, "127.0.0.1", &client2_addr.sin_addr);
    #endif

    // Client 2'ye bağlan
    if (connect(client2_sock, (struct sockaddr *)&client2_addr, sizeof(client2_addr)) < 0) {
        printf("[Server] Client 2 Baglanti Hatasi! (Client 2 acik mi?)\n");
        closesocket(client2_sock);
        closesocket(server_fd);
        cleanup_sockets();
        return -1;
    }

    // Client 2'ye gönder
    send(client2_sock, final_packet, strlen(final_packet), 0);
    printf("[Server] Paket Client 2'ye Gonderildi.\n");

    // Kapat
    closesocket(client2_sock);
    closesocket(server_fd);
    cleanup_sockets();
    return 0;
}