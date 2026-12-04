# Başlangıç ve derleme

Bu rehber varsayılan `esp32-s3-devkitc-1` PlatformIO ortamı içindir. Sensör
ve ekran seçimi kartınıza uymuyorsa önce [donanım rehberini](HARDWARE.md)
inceleyin.

## Gerekenler

- PlatformIO Core ve projede tanımlı ESP32 PlatformIO platformu
- ESP32-S3-DevKitC-1 veya uyumlu ESP32-S3 kartı
- `src/hardware_config.h` içinde seçili donanıma uygun barometre, IMU ve ekran
- USB veri kablosu; cihaza yükleme ve seri izleme için

Varsayılan PlatformIO yapılandırması Arduino-ESP32 3.3.11 / ESP-IDF 5.5.5
kullanan ESP32-S3 ortamıdır. Bağımlılıkları `platformio.ini` tanımlar.

## Derlemeden önce

1. Sensör ve ekran modelini `src/hardware_config.h` içinden seçin.
2. Modülün kullandığı alternatif I2C adresini gerekiyorsa aynı dosyada
   belirtin.
3. I2C, ekran SPI, ses ve opsiyonel GPS pinlerini
   [pin haritasıyla](HARDWARE.md#pin-haritasi) karşılaştırın.
4. GPS'in standart ortamda kapalı olduğunu ve etkinleştirme öncesi GPIO
   çakışmasını göz önünde bulundurun.

## Derleme ve kontrol

Depo kökünden:

```powershell
pio run -e esp32-s3-devkitc-1
python test/host/run_host_checks.py
```

The host suite currently has a documented configuration-check mismatch; see
the [testing guide](TESTING.md#bilinen-host-suite-engeli) before interpreting
its result.

Derleme çıktıları `.pio/build/esp32-s3-devkitc-1/` altındadır. `firmware.bin`
uygulama imajıdır; birleşik fabrika imajı üretiliyorsa PlatformIO çıktısını
ve hedef yükleyici talimatlarını kullanın.

## Yükleme ve seri izleme

```powershell
pio run -e esp32-s3-devkitc-1 --target upload
pio device monitor
```

Varsayılan seri hızı `115200` baud'dur. Uygun seri port seçimini PlatformIO
cihaz listesinden doğrulayın. Seri monitör aynı anda başka program tarafından
kullanılıyorsa kapatın.

## İlk cihaz kontrolü

Güç verdikten sonra seri başlangıç tanılamasında barometre ve IMU algılama
sonucunu, seçili ekranı ve BLE başlangıcını doğrulayın. Görüntüyü, ses
çıkışını, BLE eşleşmesini ve varsa GPS fix'ini gerçek donanımda ayrıca test
edin. Sadece derleme veya host kontrol sonucu cihaz kabulü sayılmaz; kapsam
için [test ve doğrulama rehberine](TESTING.md) bakın.
