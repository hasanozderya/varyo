# Sorun giderme

Önce güvenli ve geri alınabilir kontrolleri yapın. Besleme veya kablolama
şüphesi varsa cihazın enerjisini kesin; enerji altındayken modül takıp
çıkarmayın. Bir log satırı tek başına donanım arızasının kesin kanıtı değildir.

| Belirti | Güvenli ilk kontrol | Kaynak / sonraki adım |
|---|---|---|
| Seri monitörde çıktı yok | USB veri kablosu, seçili COM port, `115200` baud ve portu kullanan başka uygulama olup olmadığını kontrol edin. | [Başlangıç rehberi](GETTING_STARTED.md); `platformio.ini` seri ayarları |
| Barometre `begin()=HATA` | Enerjiyi kesin; I2C SDA/SCL, besleme ve seçili sensör/adresi kontrol edin. Yeniden başlatıp başlangıç tanısını okuyun. | [Donanım rehberi](HARDWARE.md), [barometre seçimi](hardware/BAROMETER_SELECTION.md), `src/hardware_config.h`, `src/vario_task.cpp` |
| IMU `begin()=HATA` veya kalibrasyon `YOK` | Sensör model/adresini kontrol edin. IMU kalibrasyonu gerekiyorsa cihazı sabit ve yerde tutun; uçuşta başlatmayın. | [IMU seçimi](hardware/IMU_SELECTION.md), [kalibrasyon](CALIBRATION.md), `src/vario_task.cpp` |
| Barometre çalışıyor ama IMU füzyonu devrede değil | Başlangıç tanısındaki `kayitli_yer_kalibrasyonu` alanını, kalibrasyon durumunu ve sensör sıcaklığı sınırını kontrol edin. Bu durumda firmware barometrik vario ile çalışabilir. | [Kalibrasyon](CALIBRATION.md), `src/vario_task.cpp` |
| Ekran boş veya yanlış çiziyor | Enerji kesikken ekran modelini, SPI CS/DC/RST ve seçilen ekran sürücüsünü karşılaştırın. | [Ekran seçimi](hardware/DISPLAY_SELECTION.md), [pin haritası](HARDWARE.md#pin-haritasi), `src/hardware_config.h` |
| Telefon BLE cihazını bulamıyor veya eşleşemiyor | Varsayılan firmware'de BLE'nin etkin olduğunu doğrulayın; Android Bluetooth izni/eşleştirmesini ve daha önceki bağı kaldırıp yeniden eşleştirmeyi deneyin. | [BLE/Android rehberi](integrations/BLE_ANDROID.md), `platformio.ini`, `src/ble_task.cpp` |
| GPS verisi veya fix yok | GPS varsayılan derlemede kapalıdır. Etkinleştirme ve UART pin atamasını doğrulayın; GPIO1 varsayılan SPI SCK ile çakışır. | [Donanım rehberi](HARDWARE.md#gps-ve-gpio1-cakismasi), `platformio.ini`, `src/hardware_config.h` |
| Vario sesi yok | Başlangıçta `Audio: MAX98357A I2S ready` mesajını arayın; GPIO4/5/6 bağlantısını, ses ayarını ve hoparlör bağlantısını düşük seviyede kontrol edin. `audioReady` tek başına hoparlörün ses verdiğini kanıtlamaz. | [Donanım rehberi](HARDWARE.md), [BLE ayar alanları](integrations/BLE_ANDROID.md), `src/audio_output.cpp`, `src/shared_state.cpp` |
| Güç düğmesi uykuya geçirmiyor | Başlangıç logunda `Power button disabled` varsa seçilen donanım kombinasyonu bu işlevi desteklemiyor olabilir. Destekleniyorsa GPIO9-GND düğmesini en az 3 saniye basılı tutup bırakın. | [Güç/uyku donanım notları](HARDWARE.md#guc-ve-uyku-dugmesi), `src/power_control.cpp`, `src/power_button.h` |
| Remote ID hedefi veya yakınlık görünmüyor | `getRemoteId` ile `scanning`, `scanError`, hedef ve yakınlık alanlarını kontrol edin. Hedef sayımı ile yerel GPS'e bağlı yakınlık hesabı aynı koşullara sahip değildir. | [Remote ID rehberi](REMOTE_ID.md), `src/remote_id.cpp`, `src/remote_id_radio.cpp` |
| Basınç analiz aracı örnek toplamıyor | Cihazın `@VARIO` akışı verdiğini, seri portun başka uygulamada açık olmadığını ve `115200` baud'u doğrulayın. | [Basınç analiz rehberi](tools/PRESSURE_ANALYZER.md), `test/host/pressure_serial_checks.py` |
| Host kontrolleri `no-ble` ortamı hatasıyla duruyor | Hata metnindeki ortam adını doğrulayın; testin beklediği ortam `platformio.ini` içinde yoksa sonraki testler çalışmamıştır. | [Test rehberi](TESTING.md#bilinen-host-suite-engeli), `test/host/core_separation_checks.py` |

## Tanılamayı paylaşırken

Yardım isterken kart/modül modellerini, seçili derleme bayraklarını, yeniden
üretme adımlarını ve ilgili başlangıç/seri log bölümünü ekleyin. Kişisel
kimlikleri, BLE eşleşme bilgilerini veya konum kayıtlarını paylaşmadan önce
çıkarın. Değişikliği değerlendirirken [mimarideki modül sınırlarına](ARCHITECTURE.md)
ve ilgili [donanım seçimine](HARDWARE.md) bakın.
