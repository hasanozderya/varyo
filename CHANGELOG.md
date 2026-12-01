# Changelog

## [2.3.0] - 2026-10-02

### Added
- BLE Legacy Advertising üzerinden OpenDroneID/Remote ID yayınlarını alma, doğrulama ve en fazla 16 hava aracını izleme.
- Remote ID durumunu ve yakındaki hedefleri uygulamaya aktaran `6e400007-b5a3-f393-e0a9-e50e24dcca9e` GATT karakteristiği.
- Alım, yakınlık uyarısı, yatay/dikey uyarı sınırları ve yayın ayarları için kimliği doğrulanmış `getRemoteId` / `setRemoteId` komutları.
- Geçerli GPS konumu varken yamaç paraşütü için deneysel, oturuma özel kimlikle BLE Remote ID yayını.
- `status.capabilities` içinde Remote ID alım/yayın ve taşıma desteği bilgileri.

### Changed
- Remote ID ayarları NVS'ye geri okunarak doğrulanır; konum yayını cihaz her yeniden başladığında açık kullanıcı onayı gerektirir.
- Bozuk, eksik, eski veya sıra dışı Remote ID paketleri hedef ve yakınlık uyarısı üretmeden reddedilir.
- GPS bağlandı/koptu konuşma örnekleri yerine yükselen/alçalan kısa durum tonları kullanılır; yaklaşık 119 KiB flash alanı boşaltılır.

### Limitations
- Yayın ve alım BLE Legacy OpenDroneID ile sınırlıdır; BLE 5 Extended Advertising ve Wi-Fi NAN desteği yoktur.
- Deneysel yamaç paraşütü yayını resmî UAS Remote ID uygunluğu veya sertifikasyonu sağlamaz.

## [2.2.0] - 2026-10-02

### Added
- I2S ses çıkışının gerçek hazır/hata durumu ve hata sayacı.
- BLE sağlık bitleri: ses çıkışı hazır ve doğrulanmış ayar kaydı; paket v1, 20 bayt korunur.
- status.capabilities ve tek grup ile ses/filtre ayarı güncelleme.
- Firmware imajında gerçek proje adı, firmware sürümü ve derleme tarihi.
- Üretim JSON komutları, trend/günlük, uçuş/ses yönetimi ve TFT için gerçek cJSON ile host kontrolleri.

### Fixed
- TFT'de altı haneli eşleşme PIN'i ve gerçek bağlantı/kimlik doğrulama durumu.
- Sensör hatasından sonra aynı değerle toparlanırken ekranda kalan "--".
- GPS irtifası eksikse geçerli hareket verisinin gizlenmesi ve geçersiz hareketin gösterilmesi.
- 320×240 panel dışına taşan alt satır ve metin boyutları.
- MSL irtifaya göre sahte iniş/zemin yakınlığı ve varsayılan tam sinyal gösterimi kaldırıldı.
- Konuşmanın canlı ses kapatmaya ve 200 ms ölçüm heartbeat'ine uymaması; I2S kurtarmasında eski konuşmanın yeniden çalması.
- Ayar kaydı geri okunmadan başarı sayılmıyor; NVS hatası sağlık durumuna yansıyor.
- Bozuk ayar kurtarmasında tüm NVS isim alanı yerine yalnız ilgili anahtar değiştirilir.
- Komut boyutu/JSON derinliği sınırlaması ve null giriş korunması.
- Geçersiz sayısal değerler trend geçmişine eklenmiyor.

### Documentation
- TFT, pinler, paket hızı, PCM ses, firmware/telefon görevleri ve gerçek doğrulama kapsamı güncellendi.

## [2.1.0]

### Added
- BMI270 IMU desteği
- BLE GPS ve health karakteristikleri
- Flight session controller
- PSRAM trend buffer desteği
- Runtime konfigürasyon sistemi

### Changed
- Sensör supervisor refactor
- Vario estimator iyileştirmesi
- BLE v1 telemetriye GPS ve sağlık karakteristikleri

## [2.0.0]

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
