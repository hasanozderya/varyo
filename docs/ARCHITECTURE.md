# Firmware mimarisi

Arduino `setup()` donanımı ve ortak depoları başlatır, sonra FreeRTOS
görevlerini oluşturur. Sensör/vario döngüsü Core 0'da daha yüksek önceliklidir;
UI/GPS, bakım ve isteğe bağlı BLE işleri Core 1'de yürür. Arduino `loop()`
boşta bekler; sürekli işler ayrı görevlerdedir.

## Görevler ve veri akışı

| Görev/bileşen | Sorumluluk |
|---|---|
| `VarioTask` — Core 0 | Sensör denetimi, IMU/barometre örnekleri, füzyon, uçuş durumu ve trend güncellemesi; hedef çevrim 100 Hz |
| `UiTask` — Core 1 | Ekranı güncelleme; GPS etkinse UART/NMEA işleme ve GPS durumunu yayımlama |
| `AudioI2S` — Core 1 | PCM üretimi ve I2S ses çıkışı |
| `Maintenance` — Core 1 | IMU kalibrasyon depolama kuyruğu ve periyodik tanılama |
| `BleTask` — Core 1 | GATT komutları/telemetri, XCTrack akışı ve Remote ID radyo servisi; BLE build flag'i kapalıysa oluşturulmaz |

Ölçüm yolu `SensorSupervisor` üzerinden barometre ve IMU sağlığını izler,
`VarioEstimator` ile tahmin üretir ve sonuçları `SharedState` üzerinden
gösterim/ses/BLE tüketicilerine sunar. IMU füzyonu kullanılamadığında
barometrik vario yedek yolu bulunur. Ayrıntılı donanım ve kalibrasyon bilgisi
için [Donanım](HARDWARE.md) ve [Kalibrasyon](CALIBRATION.md) rehberlerine bakın.

## BLE ve telefon sınırı

BLE görevi bir telefon bağlantısı için GATT servisini ve komut kuyruğunu
yönetir. Komutlar BLE geri çağrısında çalıştırılmaz; tam satır olarak kuyruğa
alınır ve seri kontrol yolunda işlenir. GPS etkinse XCTrack/NMEA aktarımı aynı
TX karakteristiğini JSON komut yanıtlarıyla paylaşır; abonelik modu akışı
belirler. Remote ID alımı/yayını da BLE radyo katmanındadır.

Telefon, cihazdan telemetri ve durum alır; uçuş dosyalarını ve uygulamaya özgü
harita/hava sahası özelliklerini kendisi yönetir. Firmware'in sorumluluk
sınırları için [entegrasyon özeti](../INTEGRATION.md), protokol için
[BLE rehberi](integrations/BLE_ANDROID.md) kullanın.

## Kaynakta nereden başlanır

- `src/main.cpp`: başlangıç ve görev oluşturma
- `src/runtime_config.h`: periyodik iş hızları ve debug seçenekleri
- `src/vario/`: vario tahmini, sensör gözetimi ve uçuş oturumu
- `src/imus/`, `src/barometers/`: sensör sürücüleri ve IMU füzyonu
- `src/shared_state.h`: görevler arası yayımlanan durum
- `src/ble_task.cpp`, `src/ble_protocol.cpp`, `src/ble_commands.cpp`: GATT, paket ve JSON komutları
- `src/remote_id.cpp`, `src/remote_id_radio.cpp`, `src/remote_id_store.cpp`: Remote ID doğrulama, radyo ve ayar saklama

Derleme/test kapsamı ve fiziksel cihaz kontrolleri
[test rehberinde](TESTING.md) açıklanır.
