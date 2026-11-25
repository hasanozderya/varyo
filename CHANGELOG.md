# Changelog

## [Unreleased]

### Added
- README.md - Proje dokümantasyonu
- INTEGRATION.md - ESP32 + Flutter entegrasyon rehberi
- Geliştirilmiş .gitignore
- Modern OLED ekran arayüzü
  - Vario gauge (arc gösterge, -5 ile +5 m/s)
  - Renk kodlu lift/sink göstergesi
  - Altitude progress bar (0-3000m)
  - GPS hız ve yön (km/h ve derece)
  - BT sinyal göstergesi
  - Otomatik landing mode (500m altında)
  - Landing guidance compass
  - Modern renk paleti ve panel düzeni

### Changed
- Dokümantasyon iyileştirmeleri
- Display driver tamamen yeniden tasarlandı

## [2.1.0] - 2024-09-30

### Added
- BMI270 IMU desteği
- BLE GPS ve health karakteristikleri
- Flight session controller
- PSRAM trend buffer desteği
- Runtime konfigürasyon sistemi

### Changed
- Sensör supervisor refactor
- Vario estimator iyileştirmesi
- BLE protokol v2

## [2.0.0] - 2024-09-15

### Added
- Multi-sensor desteği (barometre + IMU)
- Kalman filter sensör füzyonu
- BLE telemetri
- GPS desteği
- OLED display
- I2S audio output

### Changed
- Complete refactor
- FreeRTOS task yapısı
