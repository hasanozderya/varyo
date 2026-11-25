# ESP32 Vario - Havacılık Varyometresi

ESP32-S3 tabanlı, çoklu sensörlü havacılık varyometresi cihazı. Paragliding, yelken kanat ve planör uçuşları için geliştirilmiştir.

## Özellikler

- Çoklu sensör desteği (barometre + IMU + GPS)
- Kalman filtre ile sensör füzyonu
- Gerçek zamanlı vario (yükseklik ve tırmanış hızı)
- BLE ile telefon iletişimi
- OLED ekran desteği
- PCM ses çıkışı (yükseliş/düşüş sesi)
- Uçuş modu tespiti
- GPS navigasyon ve takip
- Runtime konfigürasyon ve tuning
- PSRAM desteği

## Donanım

### Gerekli Bileşenler
- ESP32-S3-DevKitC-1 (4MB flash)
- Barometre (MS5607/MS5611/BMP280/BMP388/BMP580/DPS310/LPS22HB/BME280)
- IMU (MPU6050/LSM6DS3/LSM6DS3TR/LSM6DSOX/BMI160/BMI270/BNO055)
- GPS modülü (UART)
- ILI9341 OLED ekran (SPI)
- I2S ses modülü (buzzer)

### Pin Bağlantıları

| Pin | Fonksiyon |
|-----|-----------|
| 8   | I2C SDA |
| 9   | I2C SCL |
| 1   | GPS TX |
| 2   | GPS RX |
| 10  | Display CS |
| 11  | Display DC |
| 12  | Display RST |
| 13  | Display Backlight |
| 14  | SPI SCK |
| 15  | SPI MOSI |
| 16  | SPI MISO |
| 4   | Audio DATA |
| 5   | Audio BCLK |
| 6   | Audio WS |

## Kurulum

### Gereksinimler
- PlatformIO CLI veya VS Code with PlatformIO extension
- Arduino ESP32 platform 55.03.311+
- ESP-IDF 5.5.5

### Sensör Seçimi

Farklı sensör kombinasyonları için build flags kullanın:

#### IMU Seçimi
```bash
# MPU6050 (varsayılan)
pio run

# LSM6DS3
pio run -e esp32-s3-devkitc-1 --build-flags="-DVARIO_IMU_TYPE=2"

# BMI270
pio run -e esp32-s3-devkitc-1 --build-flags="-DVARIO_IMU_TYPE=6"
```

#### Barometre Seçimi
```bash
# MS5607 (varsayılan)
pio run

# BMP280
pio run -e esp32-s3-devkitc-1 --build-flags="-DVARIO_BAROMETER_TYPE=3"

# BMP580
pio run -e esp32-s3-devkitc-1 --build-flags="-DVARIO_BAROMETER_TYPE=9"
```

### Derleme ve Yükleme

```bash
# Derleme
pio run

# Yükleme
pio run --target upload

# Seri monitör
pio device monitor
```

## BLE Protokolü

Cihaz BLE üzerinden şu servisleri sağlar:

| Servis | UUID | Açıklama |
|--------|------|----------|
| Vario Service | 6e400001-b5a3-f393-e0a9-e50e24dcca9e | Ana servis |
| Command RX | 6e400002-b5a3-f393-e0a9-e50e24dcca9e | Komut alımı (Write) |
| JSON TX | 6e400003-b5a3-f393-e0a9-e50e24dcca9e | JSON cevap (Indicate) |
| Telemetry | 6e400004-b5a3-f393-e0a9-e50e24dcca9e | Canlı telemetri (Notify) |
| GPS | 6e400005-b5a3-f393-e0a9-e50e24dcca9e | GPS verileri (Notify) |
| Health | 6e400006-b5a3-f393-e0a9-e50e24dcca9e | Cihaz sağlığı (Notify) |

### Desteklenen Komutlar

- `status` - Cihaz durumu
- `getSettings` - Ayarları oku
- `setSettings` - Ayarları güncelle (fusion + audio parametreleri)
- `calibrateAltitude` - Yükseklik kalibrasyonu
- `calibrateImu` - IMU yer kalibrasyonu
- `startFlight` - Uçuş başlat
- `stopFlight` - Uçuş durdur
- `getLog` - Debug log oku
- `getTrend` - Trend verileri

Detaylı protokol bilgisi için companion Flutter uygulamasının PROTOCOL.md dosyasına bakın.

## Yapılandırma

### Fusion Parametreleri
- `alpha` - Complementary filter alpha
- `kfA` - Kalman filter acceleration variance
- `kfAB` - Kalman filter acceleration bias variance
- `kfBaro` - Kalman filter barometer variance
- `qnh` - QNH (hPa)
- `kAdapt` - Adaptation factor

### Audio Parametreleri
- `deadband` - Deadband (m/s)
- `climbMax` - Maximum climb (m/s)
- `sinkAlarm` - Sink alarm (m/s)
- `toneMin` - Minimum tone (Hz)
- `toneMax` - Maximum tone (Hz)
- `sinkTone` - Sink tone (Hz)
- `strongSink` - Strong sink (m/s)
- `hysteresis` - Hysteresis (m/s)
- `volume` - Volume (0-100)
- `periodMin` - Minimum period (ms)
- `periodMax` - Maximum period (ms)
- `weakLift` - Weak lift enable
- `altitudeAlert` - Altitude alert enable
- `altitudeLimit` - Altitude limit (m)
- `altitudeMargin` - Altitude warning margin (m)

## Mimari

### Task Yapısı
- **Core 0**: Vario task (100Hz sensör füzyonu)
- **Core 1**: UI task (GPS + OLED), BLE task, Maintenance task

### Modüller
- `vario/` - Vario estimator, flight controller, sensor supervisor
- `barometers/` - Barometre sürücüleri
- `imus/` - IMU sürücüleri
- Sensör füzyonu (Kalman filter)
- BLE iletişim
- Display driver (modern OLED arayüzü)
- Audio output

### OLED Ekran Arayüzü

**Modern Özellikler:**
- Vario gauge (arc gösterge, -5 ile +5 m/s)
- Renk kodlu lift/sink göstergesi
- Altitude progress bar (0-3000m)
- GPS hız ve yön
- BT sinyal göstergesi
- Flight mode gösterimi
- Otomatik landing mode (500m altında)
- Landing guidance (compass-style)

**Renk Paleti:**
- Cyan: Primary accent
- Green: Success/lift
- Yellow: Warning/weak sink
- Red: Danger/strong sink
- Blue: Info/GPS

## Companion Uygulama

Android Flutter uygulaması ile entegrasyon için:
- [Vario BLE](../vario_ble) - Android uygulaması

Detaylı entegrasyon bilgisi için:
- [INTEGRATION.md](INTEGRATION.md) - ESP32 + Flutter entegrasyon rehberi

## Değişiklikler

Sürüm geçmişi için [CHANGELOG.md](CHANGELOG.md) dosyasına bakın.

## Lisans

Bu proje kişisel ve eğitim amaçlıdır.

## Katkıda Bulunma

Katılımcıların çekme isteği (pull request) oluşturarak katkıda bulunmasını teşvik ediyoruz.

## Destek

Sorular için GitHub Issues kullanın.
