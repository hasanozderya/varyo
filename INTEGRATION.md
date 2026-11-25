# ESP32 Vario + Flutter BLE - Entegrasyon Rehberi

Bu doküman, ESP32 firmware ve Flutter uygulamasının birlikte nasıl çalıştığını açıklar.

## Sistem Genel Bakış

```
┌─────────────────┐         BLE          ┌─────────────────┐
│   ESP32 Vario   │ ◄──────────────────► │ Flutter App     │
│                 │                      │                 │
│  ┌───────────┐  │                      │  ┌───────────┐  │
│  │ Barometer │  │                      │  │ VarioPage │  │
│  │   + IMU   │  │                      │  │           │  │
│  └───────────┘  │                      │  └───────────┘  │
│       │         │                      │       │         │
│       ▼         │                      │       ▼         │
│  ┌───────────┐  │                      │  ┌───────────┐  │
│  │Vario Task │  │  Telemetry (20B)     │  │BLE Control │  │
│  │  (100Hz)  │  │ ──────────────────► │  │           │  │
│  └───────────┘  │                      │  └───────────┘  │
│       │         │                      │       │         │
│       ▼         │                      │       ▼         │
│  ┌───────────┐  │                      │  ┌───────────┐  │
│  │ BLE Task  │  │  JSON commands      │  │ Commands  │  │
│  │           │  │ ◄────────────────── │  │           │  │
│  └───────────┘  │                      │  └───────────┘  │
└─────────────────┘                      └─────────────────┘
```

## Veri Akışı

### ESP32 → Flutter (Telemetri)

**Vario Task (100Hz)** sensör verilerini işler:
1. Barometre ve IMU'dan veri oku
2. Kalman filtre ile füzyon
3. SharedState'e yaz
4. BLE Task telemetri paketi oluştur (20 byte)
5. BLE üzerinden notify

**Flutter App** telemetri alır:
1. BLE notify callback
2. 20 byte paketi decode
3. VarioTelemetry model'e dönüştür
4. UI'da göster (vario_page.dart)
5. Grafikleri güncelle

### Flutter → ESP32 (Komutlar)

**Flutter App** komut gönderir:
1. JSON komut oluştur
2. BLE write with response
3. Cevabı bekle (indicate)
4. Sonucu işle

**ESP32 BLE Task** komut işler:
1. BLE write callback
2. JSON parse
3. Komutu execute
4. Sonucu JSON olarak indicate

## Servisler ve Karakteristikler

### Vario Service
UUID: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`

### Karakteristikler

| Karakteristik | UUID | Yön | Özellik | Kullanım |
|---------------|------|-----|---------|----------|
| Command RX | 6e400002 | Write | Write with response | Komut gönderme |
| JSON TX | 6e400003 | Indicate | Indicate | JSON cevap |
| Telemetry | 6e400004 | Notify | Notify | Canlı telemetri |
| GPS | 6e400005 | Notify | Notify | GPS verileri |
| Health | 6e400006 | Notify | Notify | Cihaz sağlığı |

## Kurulum Adımları

### 1. ESP32 Firmware Hazırlığı

```bash
cd varyo
pio run
pio run --target upload
```

Seri monitör ile kontrol:
```bash
pio device monitor
```

### 2. Flutter Uygulaması Hazırlığı

```bash
cd vario_ble
flutter pub get
flutter run
```

### 3. Bağlantı

1. ESP32'yi aç (BLE advertising başlar)
2. Flutter uygulamasında "Tara" butonuna bas
3. Cihazı seç ve bağlan
4. Telemetri akışı başlar

## Örnek Kullanım Senaryoları

### Senaryo 1: Yükseklik Kalibrasyonu

**Flutter:**
```dart
await controller.calibrateAltitude(altitude: 500);
```

**ESP32:**
1. Komut al: `{"id":1,"cmd":"calibrateAltitude","params":{"altitude":500}}`
2. Basınç oku
3. QNH hesapla
4. Ayarları kaydet (NVS)
5. Cevap gönder: `{"id":1,"ok":true,"result":{"qnh":1013.25,"altitude":500}}`

### Senaryo 2: Uçuş Başlatma

**Flutter:**
```dart
await flightController.startFlight();
```

**ESP32:**
1. Komut al: `{"id":2,"cmd":"startFlight"}`
2. Flight mode değiştir
3. Kayıt başlat
4. Cevap gönder

### Senaryo 3: Ayarları Güncelleme

**Flutter:**
```dart
await controller.setSettings(
  fusion: VarioFusionSettings(alpha: 0.95, qnh: 1013.25),
  audio: VarioAudioSettings(volume: 80, toneMin: 400),
);
```

**ESP32:**
1. Komut al
2. Parametreleri validate et
3. NVS'e kaydet
4. Runtime'a uygula
5. Cevap gönder

## Senkronizasyon

### Telemetri Senkronizasyonu

- ESP32: 100Hz üretim
- BLE: ~10Hz notification rate (güç tasarrufu)
- Flutter: 10Hz güncelleme
- UI: 1-2Hz render (performans)

### GPS Senkronizasyonu

- GPS: 1-10Hz (bağlı olarak)
- BLE: Notify sadece veri değiştiğinde
- Flutter: Otomatik handle

### Health Senkronizasyonu

- ESP32: 1Hz güncelleme
- BLE: Notify
- Flutter: 1Hz kontrol

## Hata Yönetimi

### Bağlantı Kopması

**ESP32:**
- onDisconnect callback
- Advertising restart
- SharedState reset

**Flutter:**
- Bağlantı durumu güncelle
- Otomatik yeniden bağlanma (exponential backoff)
- UI uyarısı

### Komut Hatası

**ESP32:**
- JSON parse hatası → error response
- Parametre hatası → error response
- Execution hatası → error response

**Flutter:**
- Error response handle
- UI'da göster
- Retry mekanizması

### Telemetri Kopması

**Flutter:**
- Packet age monitor
- 2s timeout → stale warning
- 5s timeout → disconnected

## Performans Optimizasyonu

### ESP32 Tarafı

1. **BLE MTU**: Maksimum MTU kullan (default 23, negotiate 512)
2. **Notification rate**: Gereksiz notification azalt
3. **Queue sizes**: Optimal queue size (komut için 10, telemetri için 3)
4. **Stack sizes**: Core-specific stack optimization

### Flutter Tarafı

1. **UI update**: 1-2Hz render yeterli
2. **Chart sampling**: 10Hz'den 2Hz'e düşür
3. **Memory disposal**: Gereksiz nesneleri temizle
4. **Stream cancellation**: Dispose'de stream'leri cancel et

## Güvenlik

### Pairing

- ESP32: LE Secure Connections
- Passkey display (6 digit)
- Bonding (saved pairing)

### Authentication

- ESP32: Authenticated writes (health karakteristiği)
- Flutter: İzin kontrol

### Data Integrity

- BLE: CRC kontrol
- JSON: Validate before execute
- ESP32: Range check on parameters

## Debugging

### ESP32 Serial Debug

```bash
pio device monitor
```

Loglar:
- BLE bağlantı durumu
- Komut execution
- Sensör durumu
- Task bilgileri

### Flutter Debug

```bash
flutter run --verbose
```

Loglar:
- BLE events
- Komut gönderim
- Telemetri alım
- UI state

### Wireshark BLE Capture

- BLE sniffer ile paket capture
- Protocol analiz
- Timing analizi

## Troubleshooting

### Sorun: Telemetri Güncellenmiyor

**Çözümler:**
1. Notify subscription aktif mi?
2. ESP32 firmware versiyonu kontrol et
3. Packet age kontrol et
4. BLE MTU kontrol et

### Sorun: Komut Yanıtı Yok

**Çözümler:**
1. Write with response kullanılıyor mu?
2. Indicate subscription aktif mi?
3. JSON format doğru mu?
4. ESP32'de komut implement edilmiş mi?

### Sorun: GPS Verisi Yok

**Çözümler:**
1. GPS karakteristiği notify subscription
2. ESP32'de GPS verisi üretiliyor mu?
3. BLE notification gönderiliyor mu?

## Gelecek Geliştirmeler

1. **Firmware OTA**: BLE üzerinden firmware güncelleme
2. **IGC Kayıt**: Standart IGC formatında uçuş kaydı
3. **Live Tracking**: Sunucuya canlı veri gönderme
4. **Voice Commands**: Sesli komut desteği
5. **Multiple Devices**: Birden fazla cihaz desteği

## Kaynaklar

- ESP32 Firmware: [varyo/](./)
- Flutter App: [vario_ble/](../vario_ble/)
- BLE Protocol: [vario_ble/PROTOCOL.md](../vario_ble/PROTOCOL.md)
- Flutter Dev Guide: [vario_ble/DEVELOPER.md](../vario_ble/DEVELOPER.md)
