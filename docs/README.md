# Varyo dokümantasyonu

Bu dizin, güncel firmware kullanım ve geliştirme rehberlerinin ana
başlangıç noktasıdır. Kaynak dosyalarla uyuşmayan bir açıklama görürseniz
önce `src/hardware_config.h`, `platformio.ini` ve ilgili modülü esas alın.

## Başlamak

- [Kurulum, derleme ve cihaza yükleme](GETTING_STARTED.md)
- [Firmware/telefon sorumlulukları](../INTEGRATION.md)
- [Test kapsamı ve cihaz kabulü](TESTING.md)

## Donanım

- [Varsayılan donanım ve pin bağlantıları](HARDWARE.md)
- [IMU seçimi ve teknik ayrıntılar](hardware/IMU_SELECTION.md)
- [Barometre seçimi ve teknik ayrıntılar](hardware/BAROMETER_SELECTION.md)
- [Ekran seçimi ve teknik ayrıntılar](hardware/DISPLAY_SELECTION.md)
- [Kalibrasyon ve kalıcı ayarlar](CALIBRATION.md)

## Entegrasyonlar

- [BLE ve Android protokolü](integrations/BLE_ANDROID.md)
- [Remote ID alım/yayın sınırları](REMOTE_ID.md)
- [XCTrack kurulumu](integrations/XCTRACK_SETUP.md)

## Geliştirme ve sorun giderme

- [Firmware mimarisi](ARCHITECTURE.md)
- [Test ve donanım doğrulama](TESTING.md)
- [Sorun giderme](TROUBLESHOOTING.md)
- [Analiz ve kalibrasyon araçları](tools/README.md)

## Geçmiş ve araştırma

- [Sürüm geçmişi](../CHANGELOG.md)
- [Vario kararlılığı araştırma notları](../src/docs/VARIO_STABILITE_ARASTIRMASI_2026-09-25.md)
- [Vario kararlılığı uygulama notları](../src/docs/STABILITE_UYGULAMA_NOTLARI_2026-09-25.md)

Tarihli araştırma ve tasarım notları geçmiş kayıt niteliğindedir; güncel
kurulum talimatı olarak kullanılmamalıdır.
