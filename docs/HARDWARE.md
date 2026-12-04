# Donanım ve bağlantılar

Donanım seçimleri derleme zamanında yapılır. Bu nedenle karttaki gerçek
modüllerin modelini ve I2C adresini seçmeden firmware derlemeyin.
Yapılandırmanın kaynak noktası `src/hardware_config.h`; PlatformIO kartı,
flash boyutunu ve varsayılan özellik bayraklarını `platformio.ini` belirler.

## Mevcut varsayılanlar

| Parça/özellik | Varsayılan |
|---|---|
| Kart | ESP32-S3-DevKitC-1 |
| Flash | 4 MB |
| IMU | BMX160 (`VARIO_IMU_TYPE`) |
| Barometre | BMP388 (`VARIO_BAROMETER_TYPE`), I2C `0x76` |
| Ekran | GMG12864-06D, ST7565R SPI |
| BLE | Etkin |
| GPS | Devre dışı (`VARIO_ENABLE_GPS=0`) |
| Remote ID | Alım varsayılan açık; yayın varsayılan kapalı |

Varsayılanlar kaynak yapılandırmasının durumunu gösterir; başka bir kart veya
modül kullanıyorsanız kendi bağlantınızı doğrulayın.

## Pin haritası

| ESP32-S3 GPIO | İşlev | Not |
|---:|---|---|
| 8 | I2C SDA | Barometre ve IMU veri hattı |
| 7 | I2C SCL | Barometre ve IMU saat hattı |
| 1 | SPI SCK | Ekran SPI saati |
| 2 | SPI MOSI | Ekran SPI verisi |
| 3 | SPI MISO | ILI9341 yapılandırmasında kullanılabilir; ST7565R yazma hattında gerekmez |
| 10 | Ekran CS | SPI ekran |
| 11 | Ekran DC/RS | SPI ekran |
| 12 | Ekran RST | SPI ekran |
| 13 | Arka ışık | ILI9341 yapılandırması |
| 4 | I2S DATA | MAX98357A |
| 5 | I2S BCLK | MAX98357A |
| 6 | I2S WS | MAX98357A |
| 9 | Güç/uyku düğmesi | Düğme GPIO9 ile GND arasındadır; desteklenen donanım seçimine bağlıdır |
| 0 / 1 | GPS RX / TX | Yalnız GPS etkinleştirilirse; build flag ile değiştirilebilir |

### GPS ve GPIO1 çakışması

Varsayılan GPS pinleri GPIO0/1'dir; aynı yapılandırmada GPIO1, SPI SCK olarak
kullanılır. Standart derlemede GPS kapalıdır. GPS'i açmadan önce `VARIO_GPS_RX`
ve `VARIO_GPS_TX` build flag'lerini boşta GPIO'lara yönlendirin ve seçilen
karttaki pinleri fiziksel olarak doğrulayın; varsayılanları körlemesine
bağlamayın.

## Sensör ve ekran seçimi

Seçimleri derleme zamanında `src/hardware_config.h` içinden yapın. Desteklenen
modeller, I2C adresleri, sürücü aileleri ve model özelindeki ayrıntılar:

- [IMU seçimi](hardware/IMU_SELECTION.md)
- [Barometre seçimi](hardware/BAROMETER_SELECTION.md)
- [Ekran seçimi](hardware/DISPLAY_SELECTION.md)

Ekran SPI pinleri ile sensör I2C pinleri ayrıdır. Alternatif modüllerin
gerilim ve lojik seviyelerini üretici belgelerine göre kontrol edin; ESP32-S3
GPIO'larına kartın izin verdiği lojik seviyelerin dışını uygulamayın.

## Güç ve uyku düğmesi

GPIO9 düğmesi deep sleep/uyandırma işlevi için yalnızca desteklenen donanım
kombinasyonlarında etkinleşir. Uykuya geçiş bağlı sensörlerin ve harici
çevre birimlerinin gücünü kesmeyebilir. Düğmenin kullanılabilirliğini ve
gerçek uyku akımını son cihaz üzerinde doğrulayın; ayrıntılı sorun giderme
için [sorun giderme rehberine](TROUBLESHOOTING.md) bakın.
