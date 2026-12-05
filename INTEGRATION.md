# Firmware ve telefon uygulaması entegrasyonu

Bu firmware ölçüm, vario tahmini, yerel gösterim/ses ve BLE arayüzünü sağlar.
Telefon uygulaması cihaz verisini görüntüler, uçuş dosyalarını saklar ve kendi
uygulama özelliklerini yönetir. Android uygulaması bu firmware deposunun
parçası değildir.

## Sorumluluk sınırı

| Alan | Firmware | Telefon uygulaması |
|---|---|---|
| Basınç, IMU ve vario | Ölçer, füzyon yapar, veri güncelliğini bildirir | Telemetriyi görüntüler |
| Ayarlar | QNH, ses ve sensör filtresi modunu doğrular ve saklar; diğer sabit filtre katsayılarını değiştirmez | BLE komutu gönderir, sonucu ve ayarları tekrar okur |
| GPS | Derlemede etkinse fix, konum, hareket ve zaman bilgisi sağlar | Cihaz veya telefon konum kaynağını seçer |
| Uçuş durumu | Başlangıç/bitiş durumunu ve süreyi takip eder | Kalıcı uçuş ve IGC kayıtlarını oluşturur |
| Hava sahası ve iniş yardımı | Harita, hava sahası veritabanı veya hedef yaklaşma hesabı sağlamaz | Uygulama özelliği olarak sunabilir |
| Ses | Vario tonlarını ve firmware'deki ses kliplerini I2S ile çalar | Uygulamaya özgü telefon/TTS bildirimlerini yönetir |
| Trend | Sınırlı geçmişi RAM'de tutar ve sayfalar halinde sunar | Geçmişi alır ve görüntüler |
| Remote ID | BLE Legacy alımını ve kullanıcı tarafından etkinleştirilen deneysel yayını destekler | Uygun Remote ID arayüzünü gösterir; aktarım sertifika anlamına gelmez |

`startFlight` ve `stopFlight` cihazın uçuş durumunu değiştirir; sensörleri
sıfırlamaz ve cihazda kalıcı uçuş/IGC kaydı başlatmaz. MSL irtifa arazi
yüksekliği değildir. Remote ID yayın desteği deneysel olup uygunluk veya
sertifikasyon iddiası taşımaz.

## BLE entegrasyonu

Uygulama içinden BLE taraması ve GATT bağlantısı kullanılır; firmware Wi-Fi
erişim noktası veya web ayar arayüzü başlatmaz. Ayar komutları güvenli
eşleşme/bonding gerektirir. Telemetri, GPS, sağlık ve Remote ID bildirimlerinin
gizli olduğu garanti edilmez.

- UUID'ler, eşleşme, komutlar, paket alanları ve veri güncelliği için
  [BLE/Android protokol rehberi](docs/integrations/BLE_ANDROID.md).
- Remote ID alım/yayın kapsamı ve sınırları için
  [Remote ID rehberi](docs/REMOTE_ID.md).
- XCTrack BLE/NMEA bağlantısı için
  [XCTrack kurulum rehberi](docs/integrations/XCTRACK_SETUP.md).

## Doğrulama sınırı

Host kontrolleri üretim kodunun seçili matematik ve protokol davranışlarını
doğrular; PlatformIO derlemesi hedef için firmware imajı oluşturur. Bunlar
PIN eşleşmesi, radyo, gerçek sensörler, ekran, hoparlör veya uçuş davranışının
fiziksel cihazda doğrulandığı anlamına gelmez. Prosedür ve kapsam:
[test ve cihaz kabul rehberi](docs/TESTING.md).
