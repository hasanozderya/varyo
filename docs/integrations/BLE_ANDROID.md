# BLE ve Android protokolü

Bu belge, Varyo firmware 2.3.x ile BLE üzerinden telemetri ve komut
entegrasyonunu açıklar. Android uygulaması bu firmware deposundan ayrıdır.
Varsayılan BLE çevre birimi adı `Vario-BLE`'dir; Wi-Fi veya web ayar
arayüzü yoktur.

## Servis ve karakteristikler

Servis UUID'si `6e400001-b5a3-f393-e0a9-e50e24dcca9e`'dir. Diğer UUID'ler aynı
son bölümle kullanılır:

| UUID sonu | İşlev | GATT özellikleri |
|---|---|---|
| `0002` | RX: telefondan komut | Write with response; kimliği doğrulanmış ve şifreli yazım |
| `0003` | TX: komut yanıtı veya XCTrack metin akışı | JSON için indication; XCTrack için notify |
| `0004` | Canlı telemetri | Read + notify, 20 bayt, yaklaşık 5 Hz |
| `0005` | Cihaz GPS | Read + notify, 20 bayt, yaklaşık 2 Hz |
| `0006` | Cihaz sağlığı | Read + notify, 20 bayt, yaklaşık 2 Hz |
| `0007` | Remote ID durumu/hedef parçaları | Read + notify, 20 bayt |

Komut yazımı BLE bonding ve authenticated/encrypted GATT yazımı gerektirir.
İlk eşleşmede cihaz ekranında gösterilen altı haneli geçiş anahtarını
kullanın. Telemetri, GPS, health ve Remote ID bildirimleri şifreli bir kanal
garantisi vermez.

## Bağlanma ve abonelik

1. Android BLE taramasında servis UUID'siyle `Vario-BLE` cihazını bulun ve
   LE GATT bağlantısı kurun.
2. Servis keşfinden sonra cihazla güvenli eşleşmeyi tamamlayın; ilk seferde
   ekrandaki kodu Android eşleşme penceresine girin.
3. TX (`0003`) için indication, telemetri/GPS/health/Remote ID (`0004`–`0007`)
   için notification etkinleştirin. Her GATT descriptor işleminin callback'ini
   bekleyin; MTU/CCCD/yazımları paralel göndermeyin.
4. `status` ve `getSettings` komutlarını sırayla gönderin. Aynı anda tek
   komut bekletin ve yanıtı TX'ten eşleşen `id` ile takip edin.

TX, Android komut yanıtları için indication kullanır. XCTrack aynı
karakteristikte NMEA satırları için notify kullanır. İki CCCD biti birlikte
istenirse JSON indication önceliklidir; iki akış aynı anda birleştirilmez.
Bağlantı kesilince kısmi istek/yanıt tamponları yeni oturuma taşınmaz.

Android 12 ve üzeri sürümlerde tarama/bağlantı için ilgili
`BLUETOOTH_SCAN` ve `BLUETOOTH_CONNECT` çalışma zamanı izinlerini isteyin.
Platform belgeleri: [Android BLE izinleri](https://developer.android.com/develop/connectivity/bluetooth/bt-permissions)
ve [BluetoothGatt API](https://developer.android.com/reference/android/bluetooth/BluetoothGatt).

## JSON komut çerçevesi

RX'e UTF-8 tek satır JSON gönderin ve satırı gerçek LF (`0x0A`) ile bitirin.
CRLF de kabul edilir. Komut LF hariç en fazla 511 bayttır; BLE yazımı birden
fazla pakete bölünebilir. Taşmış veya NUL içeren satır bütünüyle reddedilir.
Sayısal değerleri JSON number olarak gönderin, string olarak değil.

```json
{"id":1,"cmd":"status"}
{"id":2,"cmd":"getSettings"}
{"id":3,"cmd":"setSettings","params":{"fusion":{"qnh":1013.25}}}
{"id":4,"cmd":"setSettings","params":{"audio":{"volume":55}}}
{"id":5,"cmd":"getRemoteId"}
{"id":6,"cmd":"setRemoteId","params":{"receive":true,"transmit":false}}
{"id":7,"cmd":"calibrateAltitude","params":{"altitude":975}}
{"id":8,"cmd":"calibrateImu","params":{"ground":true}}
{"id":9,"cmd":"getTrend","params":{"since":0,"limit":30}}
{"id":10,"cmd":"setSettings","params":{"fusion":{"kfBaroVar":0.45,"outputLpfTauS":0.06}}}
```

Komut yanıtları aynı `id` değerini taşır:

```json
{"id":1,"ok":true,"result":{}}
{"id":1,"ok":false,"error":"invalid_settings"}
```

Yanıtlar LF ile biter ve TX indication paketlerine bölünebilir. `status`
yanıtındaki `capabilities.maxCommandBytes`, `partialSettings` ve
`authenticatedCommands` alanlarını okuyun. `setSettings`, `fusion`, `audio`
veya her ikisini kabul eder; yalnız gönderilen bölümler güncellenir.
Zaman aşımı veya bağlantı kopması sonrası değişiklik komutunu körlemesine
tekrarlamayın; önce `getSettings`, `status` veya `getRemoteId` ile durumu
sorgulayın.

### Ayarlar ve kalibrasyon komutları

- `qnh`, ses ayarları ve sensör filtresi modu NVS'ye yazılır ve geri okunarak
  doğrulanır. `imuEnabled` çalışma anında değişir ve yeniden başlatmada
  varsayılanına döner; diğer fusion katsayıları derleme zamanı sabittir.
- Filtre modu `kfBaroVar` ve `outputLpfTauS` ile birlikte seçilir; yalnızca
  aşağıdaki çiftler kabul edilir. Tek alan veya farklı bir çift
  `invalid_settings` döndürür. Değişiklik çalışma sırasında uygulanır.

  | Mod | `kfBaroVar` | `outputLpfTauS` (s) |
  |---|---:|---:|
  | Hassas | 0.45 | 0.06 |
  | Dengeli (ilk açılış varsayılanı) | 0.60 | 0.08 |
  | Türbülans | 1.15 | 0.14 |

  `getSettings` her iki alanı da döndürür; eski `kfBaro` alanı mevcut
  barometre varyansının uyumluluk amaçlı eşdeğeridir.
- `getLog` çıktısının başındaki `GUNCEL AYARLAR` bölümü istek anındaki
  filtre ve ses ayarları ile son sensör durumunu gösterir. `OUTPUT_LPF_TAU_S`
  ve `KF_BARO_VAR` seçili moddan hesaplanır; `KF_ACCEL_VAR` moddan bağımsızdır.
  `GECMIS LOG` bölümündeki değerler ise olayın kaydedildiği ana aittir; özellikle
  başlangıç teşhisindeki filtre değerleri sonradan güncellenmez.
- `calibrateAltitude` geçerli barometre ölçümü ister ve QNH'yi kaydeder.
  Yeni irtifa referansı uygulama tarafında geçmişi sıfırlamayı gerektirir.
- `calibrateImu` yalnızca yerde kararlı ölçüm varken kabul edilir. `accepted`
  işlemin sonlandığını göstermez; `status.imuCalibrationStatus` ile sonucu
  takip edin.
- `startFlight` / `stopFlight` cihazın uçuş durumunu değiştirir; kalıcı
  uçuş/IGC dosyası oluşturmaz.
- `getTrend` sınırlı RAM geçmişini sayfalar. Yeniden başlatma veya irtifa
  referansının değişmesinden sonra uygulama kendi grafik geçmişini yenilemelidir.

Ayrıntılı kalibrasyon davranışı için [kalibrasyon rehberi](../CALIBRATION.md),
Remote ID komutları ve veri çerçeveleri için
[Remote ID rehberi](../REMOTE_ID.md) kullanın.

## İkili veri paketleri

Çok baytlı tamsayılar little-endian'dır. Float alanları IEEE-754 float32
biçimindedir.

### Telemetri — 20 bayt, v1

| Ofset | Tür | İçerik |
|---:|---|---|
| 0 | uint8 | Protokol sürümü: `1` |
| 1 | bit alanı | bit0 kullanılabilir barometrik ölçüm; bit1 IMU hazır; bit2 IMU kalibre; bit3 IMU füzyonu etkin; bit4 IMU kalibrasyonu sürüyor; bit5 genişletilmiş alanlar var; bit6 irtifa referans revizyon paritesi |
| 2 | uint16 | Sıra numarası |
| 4 | uint32 | Ölçüm zamanı, cihaz açılışından beri ms |
| 8 | float32 | İrtifa, m |
| 12 | float32 | Dikey hız, m/s |
| 16 | float32 | Basınç, Pa |

Tekrarlanan ölçüm zamanı yeni bir örnek değildir. Barometre/çıktı hazır değilse
irtifa ve dikey hızı geçerli ölçüm gibi göstermeyin. Bit6 yalnız bit5
etkinse yorumlanır.

### GPS — 20 bayt, v1

| Ofset | Tür | İçerik |
|---:|---|---|
| 0 | uint8 | Sürüm: `1` |
| 1 | bit alanı | bit0 fix; bit1 hız/yön geçerli; bit4–7 fix yaşı, 200 ms birimlerinde |
| 2 | uint8 | Uydu sayısı |
| 3 | uint8 | HDOP × 10; `255` bilinmiyor |
| 4 | int32 | Enlem × 10⁷ |
| 8 | int32 | Boylam × 10⁷ |
| 12 | uint32 | GPS fix zamanı, cihaz uptime ms |
| 16 | uint16 | Hız, cm/s; yalnız bit1 geçerliyken |
| 18 | uint16 | Yön, 0.01 derece; yalnız bit1 geçerliyken |

Fix ve hareket verisi 3 saniyeden eskiyse geçersiz sayılır. Uydu sayısı ve
HDOP kalite koşulları uygulama tarafında ayrıca gösterilmelidir. GPS yalnız
GPS etkin derlemede kullanılabilir.

### Health — 20 bayt, v1

| Ofset | Tür | İçerik |
|---:|---|---|
| 0 | uint8 | Sürüm: `1` |
| 1 | bit alanı | bit0 güvenli komut; bit1 yerde kararlı; bit2 ölçüm hazır; bit3 ses çıkışı hazır |
| 2 | uint8 | Ölçüm durumu: 0 füzyon; 1 eski örnek; 2 baro hatası; 3 hazırlanıyor; 4 IMU hatası; 5 IMU kalibrasyonsuz; 6 barometrik yedek |
| 3 | uint8 | Uçuş modu: 0 belirsiz, 1 yerde, 2 uçuşta, 3 tamamlandı |
| 4 | uint32 | Son ölçüm uptime ms |
| 8 | uint16 | Barometre yaşı, ms |
| 10 | uint16 | IMU yaşı, ms |
| 12 | uint32 | İrtifa referans revizyonu |
| 16 | uint16 | Ayrılmış; pil yüzdesi değildir |
| 18 | uint8 | Firmware ana sürümü |
| 19 | uint8 | Firmware alt sürümü |

Health bit4 ayrılmıştır; ayar saklama başarısı değildir. Eski ölçüm durumu
ve örnek yaşları, bağlantı sürüyor olsa bile verinin güncelliğini anlamak için
kullanılmalıdır.

### Remote ID

`0007` karakteristiğinin kontrol ve hedef parçaları, hedef sayısı ve alan
kodlaması [Remote ID rehberinde](../REMOTE_ID.md) tanımlanmıştır.

## XCTrack ve örnek kod

XCTrack ayrı bağlantı istemcisi olarak TX notify üzerinden NMEA akışı alır.
Kurulum ve kaynak seçimi için [XCTrack rehberine](XCTRACK_SETUP.md) bakın.
Kotlin yardımcıları:
[`examples/android/VarioBleCodec.kt`](../../examples/android/VarioBleCodec.kt).
