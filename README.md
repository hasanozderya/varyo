# ESP32-S3 Vario — firmware 2.2.0

ESP32-S3 tabanlı barometrik varyometre; IMU, UART GPS, ILI9341 TFT ve MAX98357A I2S ses çıkışı ile çalışır. Android istemcisi: C:/Users/ozder/StudioProjects/vario_ble.

## Mevcut özellikler

- 100 Hz ölçüm görevi, sensör füzyonu, barometrik yedek ve sensör kurtarma.
- Hareket sırasında açılış; isteğe bağlı yerde IMU kalibrasyonu ve NVS saklama.
- Ölçüm güncelliği ve ölçüm görevi watchdog'u.
- BLE v1, 20 bayt telemetri; ayrı GPS ve cihaz sağlık karakteristikleri.
- Kimliği doğrulanmış BLE komutları; altı haneli eşleşme PIN'i TFT'de gösterilir.
- Filtre/QNH ve ses ayarlarının atomik kaydı ve geri okuma doğrulaması.
- Yalnız filtre veya yalnız ses grubunu güncelleme; diğer değerler korunur.
- 16 kHz I2S vario sesleri, Türkçe uçuş/irtifa bildirimleri, hafif GPS durum tonları ve anlık ses kapatma.
- Vario tonları %18 ikinci harmonik ve 12 ms yumuşak geçiş kullanır; çöküş tonuna %15 üçüncü harmonik eklenir. MAX98357A için I2S mono slot kullanılır.
- Gerçek ses çıkışı ve ayar depolama sağlık bilgisi.
- GPS hareket/geçerlilik denetimi, uçuş başlangıç/bitiş durumu ve süre.
- RAM'de 30 dakika, 1 Hz trend geçmişi; sayfalı BLE erişimi.
- 320×240 TFT: vario, MSL irtifa, GPS hızı/yönü, eşleşme ve bağlantı durumu.
- XCTrack NMEA notify akışı; JSON komutları TX indication kullanır.

Hava sahası indirme/irtifaya göre giriş uyarıları, iniş yardımcısı ve kalıcı uçuş/IGC dosyası telefon uygulamasındadır. Firmware uçuş durumunu takip eder; cihaz üzerinde kalıcı uçuş dosyası oluşturmaz. MSL irtifa arazi üzerindeki yüksekliği göstermez; TFT'de MSL değerine dayalı iniş veya arazi güvenliği işareti yoktur.

## Donanım

Varsayılan: ESP32-S3-DevKitC-1, 4 MB flash, MS5607 ve MPU6050. Alternatif sensörler src/hardware_config.h içindeki VARIO_BAROMETER_TYPE, VARIO_BAROMETER_ADDRESS, VARIO_IMU_TYPE, VARIO_IMU_ADDRESS makrolarıyla seçilir.

| GPIO | İşlev |
|---|---|
| 8 / 9 | I2C SDA / SCL |
| 0 / 1 | GPS RX / TX (esp32-s3-devkitc-1 build has GPS disabled; when enabled the default pins are RX=0 / TX=1 and can be overridden with build flags) |
| 10 / 11 / 12 / 13 | ILI9341 CS / DC / RST / arka ışık |
| 1 / 2 / 3 | SPI SCK / MOSI / MISO |
| 4 / 5 / 6 | MAX98357A DATA / BCLK / WS |
| 7 | Uyku/uyandırma butonu: GPIO7 ile GND arasında normalde açık buton |

esp32-s3-devkitc-1 derlemesi `VARIO_ENABLE_GPS=0` ayarlar; GPS, ilgili build flag değerini değiştirerek etkinleştirilebilir. GPS açıkken varsayılan RX/TX pinleri 0/1'dir ve build flag'leriyle ezilebilir.

GMG12864-06D ST7565R SPI ekranı alternatif olarak seçilebilir; GPIO 10/11/12
CS/DC/RST, SPI SCK/MOSI/MISO 1/2/3 kullanılır. Panel dikey ve saat yönünün
tersine 90° döndürülür. Seçim ve bağlantı ayrıntıları için
[Ekran seçimi](src/docs/DISPLAY_SELECTION.md) belgesine bakın.

Batarya ADC girişi ve SD kart bağlantısı tanımlı değildir. MAX98357A hoparlörü SPK+ ve SPK- arasına bağlanır.

### Butonla uyku

BMX160/BMI160, BMP388/BMP390 ve ST7565R seçili ve GPS kapalıyken, cihaz
butonu en az 3 saniye basılı tutup bırakmak, uçuş ve bilinmeyen durum dahil
her uçuş durumunda deep sleep başlatır. **Uçuşta yanlışlıkla basılırsa cihaz
kapanır.** Devam eden IMU kalibrasyonu iptal edilebilir; başlayan kayıtlar
tamamlandıktan sonra uykuya geçilir. Diğer donanım seçimlerinde butonla uyku
devre dışıdır.

Uyku öncesinde ekran, sensörler ve Bluetooth kapatılır. Tekrar basmak cihazı
yeniden başlatır ve açılış kalibrasyonu tekrarlanır. Ekran arka ışığı ayrı
besleniyorsa ve diğer harici devreler için güç kesimi yapılmamışsa bunlar
akım tüketmeye devam edebilir. Gerçek akım ve uyandırma fiziksel olarak
doğrulanmalıdır. Bir sensör uyku komutuna yanıt vermezse cihaz yine uyur;
bir sonraki açılışta seri tanı çıktısında bildirilir.

## Derleme ve doğrulama

PlatformIO ortamı esp32-s3-devkitc-1; Arduino ESP32 3.3.11 / ESP-IDF 5.5.5 kullanır.

    python test/host/run_host_checks.py
    pio run -e esp32-s3-devkitc-1

Bluetooth reklamlarını ve BLE görevini tamamen kapatan A/B ölçüm sürümü:

    pio run -e esp32-s3-devkitc-1-no-ble
    pio run -e esp32-s3-devkitc-1-no-ble --target upload

`esp32-s3-devkitc-1` BLE açık standart sürümdür.

Firmware C++ kaynakları `.clang-format` ile tek tip tutulur. Proje kodunu
biçimlendirmek veya biçim kontrolü yapmak için Visual Studio LLVM ya da
bağımsız `clang-format` kullanılabilir:

```powershell
$clang = (Get-Command clang-format -ErrorAction SilentlyContinue).Source
if (-not $clang) {
  $clang = Join-Path $env:ProgramFiles `
    'Microsoft Visual Studio\2022\Community\VC\Tools\Llvm\x64\bin\clang-format.exe'
}
if (-not (Test-Path $clang)) {
  throw 'clang-format bulunamadı; PATH ya da Visual Studio LLVM kurulumunu kontrol edin.'
}
$files = Get-ChildItem src -Recurse -File -Include *.cpp,*.h |
  Where-Object {
    $_.FullName -notmatch '[\\/]src[\\/](generated|vendor)[\\/]'
  } | Select-Object -ExpandProperty FullName
& $clang -i $files
& $clang --dry-run --Werror $files
```

`src/generated` ve `src/vendor` bilinçli olarak kapsam dışıdır; üretilen ve
üçüncü taraf kaynakların biçimi korunur. Format değişiklikleri davranış,
sensör ayarı, pin veya BLE protokolü değiştirmemelidir.

Host kontrolleri üretim sensör matematiği, BLE kodlayıcı/JSON komutları, ayarlar, trend/günlük, uçuş/ses yönetimi ve TFT çizimini derleyip çalıştırır. Donanım, RTOS ve NVS taklit edilir. JSON ayrıştırıcısı gerçek cJSON kaynağıdır: yerel PlatformIO ESP-IDF paketinden bulunur; başka sistemde CJSON_SOURCE_DIR ile cJSON.c ve cJSON.h dizini verilir. Windows'ta Visual Studio C++ araçları, diğer sistemlerde C++17 derleyicisi gerekir.

Çıktılar .pio/build/esp32-s3-devkitc-1 dizinindedir: firmware.bin uygulama imajı; firmware.factory.bin önyükleyici ve bölüm tablosu dahil birleşik imajdır.

Cihaza yükleme ve seri izleme ayrı adımlardır:

    pio run -e esp32-s3-devkitc-1 --target upload
    pio device monitor

Host testi ve derleme gerçek cihaz kabul testi yerine geçmez. Donanımda PIN ile eşleşme, sensör kesilmesi/kurtarılması, GPS kaybı, ses kapatma, yeniden başlatmada ayarların korunması ve hareketli açılış ayrıca doğrulanır.

## Belgeler

- [Entegrasyon](INTEGRATION.md)
- [BLE paketleri ve komutları](src/docs/BLE_ANDROID.md)
- [XCTrack kurulumu](src/docs/XCTRACK_SETUP.md)
- [Ekran seçimi](src/docs/DISPLAY_SELECTION.md)
- [Canlı basınç dalgalanma analizörü](tools/README_vario_pressure_analyzer.md)
- [Değişiklikler](CHANGELOG.md)
