#include "protocol.h"

// --- 1. PARITY HESAPLAMA (Even Parity) ---
// Mantık: Metindeki tüm 1'leri say.
// Toplam sayı çift ise 0, tek ise 1 döndür.
int calculate_parity(const char* data) {
    int ones = 0;
    int len = strlen(data);
    
    for (int i = 0; i < len; i++) {
        char c = data[i];
        // Bir karakterdeki 8 biti tek tek kontrol et
        for (int j = 0; j < 8; j++) {
            // (c >> j) & 1 işlemi, j. biti kontrol eder
            if ((c >> j) & 1) {
                ones++;
            }
        }
    }
    // Modulo 2 işlemi: Kalan 0 ise çifttir, 1 ise tektir.
    return ones % 2;
}

// --- 2. CRC-16 HESAPLAMA ---
// Standart CRC-16 algoritması (Polinom: 0x8005)
// Bit düzeyinde kaydırma ve XOR işlemleri yapılır.
uint16_t calculate_crc16(const char* data, int length) {
    uint16_t crc = 0x0000; // Başlangıç değeri
    
    for (int i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i] << 8; // Byte'ı işle
        
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) // En soldaki bit 1 mi?
                crc = (crc << 1) ^ 0x8005; // Kaydır ve Polinomla XOR'la
            else
                crc <<= 1; // Sadece kaydır
        }
    }
    return crc;
}

// --- 3. PAKET AYRIŞTIRMA ---
// Gelen paket formatı: "MERHABA|CRC16|A1B2"
// Bu fonksiyon bunu 3 parçaya böler.
void parse_packet(char* packet, char* data_out, char* method_out, char* ctrl_out) {
    // strtok orijinal veriyi bozduğu için geçici bir kopya alıyoruz
    char temp[MAX_BUFFER];
    strcpy(temp, packet);
    
    char *token = strtok(temp, "|");
    if(token != NULL) strcpy(data_out, token);
    
    token = strtok(NULL, "|");
    if(token != NULL) strcpy(method_out, token);
    
    token = strtok(NULL, "|");
    if(token != NULL) strcpy(ctrl_out, token);
}

// --- 5. HAMMING KODU YARDIMCISI ---
// 4 bitlik veriden (nibble) 3 bitlik parity hesaplar
// Veri bitleri: d1, d2, d3, d4
// Parityler: p1, p2, p4
// Döndürdüğü değer: 3 bitlik sayı (0-7 arası)
int compute_hamming_nibble(int nibble) {
    // 4 bitlik veriyi ayrıştır: (örn: 1011 -> d1=1, d2=0, d3=1, d4=1)
    int d1 = (nibble >> 3) & 1;
    int d2 = (nibble >> 2) & 1;
    int d3 = (nibble >> 1) & 1;
    int d4 = (nibble >> 0) & 1;

    // Hamming Parity Formülleri (Standart 7,4 için)
    // p1 = d1 ^ d2 ^ d4
    // p2 = d1 ^ d3 ^ d4
    // p4 = d2 ^ d3 ^ d4
    
    int p1 = d1 ^ d2 ^ d4;
    int p2 = d1 ^ d3 ^ d4;
    int p4 = d2 ^ d3 ^ d4;

    // Sonucu birleştir (p4, p2, p1 şeklinde 3 bitlik sayı yap)
    return (p4 << 2) | (p2 << 1) | p1;
}

// Tüm metin için Hamming İmzası Oluştur
void calculate_hamming_string(const char* data, char* output) {
    output[0] = '\0'; // Stringi temizle
    char temp[10];

    for (int i = 0; i < strlen(data); i++) {
        unsigned char c = (unsigned char)data[i];

        // Üst 4 bit (High Nibble) ve Alt 4 bit (Low Nibble)
        int high_nibble = (c >> 4) & 0x0F;
        int low_nibble  = c & 0x0F;

        // Hesapla
        int p_high = compute_hamming_nibble(high_nibble);
        int p_low  = compute_hamming_nibble(low_nibble);

        // Hex olarak ekle (Örn: "A5" -> High parity A, Low parity 5)
        sprintf(temp, "%X%X", p_high, p_low);
        strcat(output, temp);
    }
}
uint8_t calculate_column_parity(const char* data) {
    uint8_t lrc = 0; // Başlangıç değeri 0
    int len = strlen(data);
    
    for (int i = 0; i < len; i++) {
        // Her karakteri mevcut sonuçla XOR'la
        lrc ^= (uint8_t)data[i];
    }
    return lrc;
}