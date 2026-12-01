# ESP32 Vario + Android entegrasyonu

Firmware: bu proje. Flutter uygulaması: C:/Users/ozder/StudioProjects/vario_ble.

## Görevlerin sorumluluğu

| İşlev | Cihaz | Telefon |
|---|---|---|
| Basınç, IMU ve vario | Ölçer, filtreler, güncelliği bildirir | Telemetriyi görüntüler |
| QNH ve ses/filtre ayarları | Doğrular, NVS'ye yazar, geri okuyup doğrular | Seri komut gönderir ve ayarları tekrar okur |
| GPS | Kalite, konum, hareket ve UTC durumunu sağlar | Güncel cihaz/telefon konumunu seçer |
| Uçuş başlangıç/bitiş | Uçuş durumu ve süreyi takip eder | Kalıcı uçuş ve IGC kaydı oluşturur |
| Hava sahası | Veri tabanı veya giriş uyarısı yok | OpenAIP/OpenAir, harita, irtifaya bağlı uyarı |
| İniş yardımı | Hedef veya yaklaşma hesabı yok | Doğrulanmış hedef ve güncel ölçümle hesaplar |
| Ses | I2S vario ve kayıtlı Türkçe bildirimler | Telefon TTS uyarıları |
| Trend | RAM'de 30 dakika | Sayfalı geçmişi alır |
| Pil | Ölçüm donanımı tanımlı değil | Telefon pili ayrı gösterilir |

Hava sahası ve iniş yardımcısı telefon uygulaması çalışırken kullanılır. Firmware bu özellikler varmış gibi status.capabilities döndürmez. Cihazın startFlight komutu sensörleri sıfırlamaz ve cihazda kalıcı kayıt başlatmaz.

## BLE bağlantısı

Ana servis 6e400001-b5a3-f393-e0a9-e50e24dcca9e.

| Karakteristik | UUID ilk grubunun sonu | Kullanım |
|---|---|---|
| RX | 0002 | Şifreli, kimliği doğrulanmış write with response |
| TX | 0003 | JSON için indication; XCTrack NMEA için notify |
| Telemetri | 0004 | 20 bayt, v1; 5 Hz read/notify |
| GPS | 0005 | 20 bayt, v1; 2 Hz read/notify |
| Sağlık | 0006 | 20 bayt, v1; 2 Hz read/notify |

İlk eşleşmede TFT'de görülen altı haneli PIN kullanılır. Uygulama TX'e indication, telemetri/GPS/sağlığa notification abone olur. GATT işlemleri ve komutlar sırayla yürütülür; bir yanıt beklenirken ikinci komut gönderilmez.

Komutlar UTF-8 tek satır JSON + LF biçimindedir. LF hariç en fazla 511 bayt. Yanıtın id ve ok alanları kontrol edilir; BLE write cevabı ayarın kaydedildiği anlamına gelmez.

    {"id":1,"cmd":"status"}
    {"id":2,"cmd":"getSettings"}
    {"id":3,"cmd":"setSettings","params":{"audio":{"volume":70}}}
    {"id":4,"cmd":"setSettings","params":{"fusion":{"qnh":1013.25}}}

Firmware 2.2.0 tek ayar grubunu kabul eder. Önceki sürümlerde iki grup birlikte gönderilir; status.capabilities.partialSettings destek bilgisini verir. Başarılı yanıttan sonra getSettings ile geri okuma yapılır. Yazma/geri okuma hatasında çalışan RAM ayarları değişmez ve settings_save_failed döner.

## Sağlık ve güncellik

Ana telemetri/GPS paket biçimleri değişmedi. Sağlık paketindeki bit3 gerçek ses çıkışı hazır, bit4 son ayar saklama doğrulaması başarılı anlamına gelir; yalnız firmware 2.2.0 ve sonrasında yorumlanır. Eski sürümlerde bu bitlerin sıfır olması arıza sayılmaz. Güncel telefon uygulaması teknik durum açıklamasında bu sorunları gösterir.

status içinde audioTaskRunning, audioReady, audioLastError, audioFailures, settingsStorageOk ve capabilities bulunur.

Tekrarlanan ölçüm zamanı yeni örnek değildir. GPS hareket verisi konumdan bağımsız geçerlilik denetimine sahiptir. Ölçüm akışı durduğunda vario tonu ve sesli bildirim devam etmez. Yeniden bağlantıda eski JSON parçaları yeni oturuma taşınmaz.

## Çalışma hızları

- Core 0: 100 Hz sensör/vario; ölçüm watchdog'u.
- Core 1: 500 Hz GPS servis döngüsü; 5 Hz TFT.
- BLE: 5 Hz telemetri, 2 Hz GPS/sağlık; JSON parçalı indication.
- Ses: bağımsız Core 1 I2S görevi, 16 kHz PCM.
- Bakım: IMU kalibrasyon kaydı, periyodik teşhis.

## Doğrulama

    python test/host/run_host_checks.py
    pio run -e esp32-s3-devkitc-1

Telefon projesinde:

    flutter analyze --no-pub
    flutter test --no-pub --concurrency=1
    flutter build apk --debug --no-pub

Gerçek cihazda PIN eşleşmesi, BLE kopup yeniden bağlanma, sensör/GPS kaybı, hoparlör/ses kapatma ve yeniden başlatmada ayarların korunması ayrıca denenir. Derleme veya host kontrolü cihazda test yapılmış olduğu anlamına gelmez.

Ayrıntılı sınırlar ve paket ofsetleri: [BLE_ANDROID.md](src/docs/BLE_ANDROID.md).
