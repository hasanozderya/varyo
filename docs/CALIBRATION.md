# Kalibrasyon ve ayar saklama

Firmware'de kalibrasyon adı altında farklı ömürlere sahip değerler bulunur.
Sabit sensör düzeltmeleri, açılışta hesaplanan değerler ve kullanıcı
kalibrasyonlarının saklama davranışı birbirinden farklıdır.

## QNH ve irtifa referansı

QNH ilk açılışta `1013.25 hPa` varsayılır; geçerli kullanıcı ayarı NVS'de
`vario/qnh` anahtarında saklanır. BLE `setSettings` ile QNH güncellenebilir.
Yazma geri okunup doğrulanır; başarısız olursa çalışan ayar değiştirilmez ve
komut hata döndürür.

`calibrateAltitude` geçerli barometre ölçümü ve bilinen irtifa gerektirir.
Firmware bu referanstan QNH hesaplayıp aynı kalıcı ayara yazar. Yeni irtifa
referansını alan uygulama kendi irtifa geçmişini yeniden başlatmalıdır.
Komut alanı, hata yanıtları ve telemetri referans biti
[BLE rehberinde](integrations/BLE_ANDROID.md) açıklanır.

## Ses ve sensör filtresi ayarları

Ses ayarları `vario/audio_settings` anahtarında saklanır ve yazıldıktan sonra
geri okuma ile doğrulanır. Sensör filtresi modu `vario/filter_mode` içinde
saklanır: Hassas (0.45, 0.06 s), Dengeli (0.60, 0.08 s) veya Türbülans
(1.15, 0.14 s). İlk açılış varsayılanı Dengeli'dir. Diğer fusion katsayıları
derleme zamanı `src/tuning_defaults.h` içinde sabittir; BLE'den gönderilseler
bile yalnız derlenmiş değerlerle aynı olduklarında kabul edilirler. IMU fusion
açık/kapalı durumu başlangıçta varsayılanına döner.

## İvmeölçer offset ve scale

Üç eksenli sabit ivmeölçer `accelOffsetG` ve `accelScale` düzeltmeleri
`src/imus/ImuFusion.h` içindeki `ImuFusionConfig` değerlerinden gelir.
Kalibrasyon dosyası (`src/hardware_config.h`) seçimine göre değil, bu
yapılandırmaya göre uygulanır; NVS'ye yazılmaz. Katsayıları çıkarmak için
[IMU seçim rehberindeki altı yüz yöntemi](hardware/IMU_SELECTION.md) ve
`tools/calibrate_accel.py` aracını kullanın.

## IMU zemin kalibrasyonu

BLE `calibrateImu` komutu yalnızca cihaz kararlı yerdeyken kabul edilir.
İşlem kısa bir sabit örnek penceresi toplar; kabul yanıtı işlemin bittiği
anlamına gelmez. Sonucu `status.imuCalibrationStatus` üzerinden izleyin.
Kalibrasyon sırasında cihazı oynatmayın ve uçuşta başlatmayın.

Başarılı işlem sensör tipine göre ayrı `imu_cal/sensor_<type>` kaydına yalnızca
üç eksenli gyro bias'ını ve ölçüm sıcaklığını yazar. V5 kayıt biçimi
kullanılır; önceki V4 kayıtları da okunabilir. Sıcaklık farkı kontrolü
hesaplanır, ancak mevcut füzyon yolu kayıt bulunmasını veya sıcaklık farkının
10°C altında olmasını şart koşmaz.

Açılışta kayıtlı gyro bias uygulanır. Bir saniyelik sakin IMU penceresi,
gyro vektörünün standart sapması ve ortalama büyüklüğü 1,5 °/s altında,
ivme normu ve yönü kararlıysa yönelimi, kütleçekimi tabanını ve gyro residual
bias'ını hesaplar. Örnek sayısı da yeterli olmalıdır. Bu değerler RAM'de kalır.
Hareketli veya yetersiz örnekler kalibrasyon için kabul edilmez; hazır
barometrik vario ve sesi IMU'yu beklemez. IMU daha sonra sakinleşirse füzyon
ayrıca iki saniyelik yerleşme süresi ve barometre hazırlığından sonra devreye
girer. Bu kontroller tüm hareket türlerini ayırt etmeyi garanti etmez.

Kalman ivme bias sınırı büyük bir yönelim veya kalibrasyon hatasını
düzelteceğini ya da belirli sürede yakınsayacağını garanti etmez.
Açılışta seçili olmayan bilinen IMU
tiplerinin eski kalibrasyon kayıtları temizlenir; seçili sensörün kaydı ve
IMU kalibrasyon alanı dışındaki NVS ayarları korunur.

## İlgili rehberler

- [IMU sensör seçimi ve eksen kalibrasyonu](hardware/IMU_SELECTION.md)
- [BLE kalibrasyon komutları ve durum alanları](integrations/BLE_ANDROID.md)
- [Donanım bağlantıları](HARDWARE.md)
