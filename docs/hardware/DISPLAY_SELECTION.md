# Ekran seçimi

Varsayılan kart ve pin haritası için [donanım rehberine](../HARDWARE.md) bakın.

Bu donanım yapılandırmasında varsayılan ekran GMG12864-06D 128×64 ST7565R'dir.
ILI9341 TFT ekranı kullanmak için `src/hardware_config.h` içindeki seçimi
`DISPLAY_ILI9341` olarak değiştirin. ST7565R seçimi:

```cpp
#define VARIO_DISPLAY_TYPE DISPLAY_ST7565R_SPI
```

ST7565R paneli SPI ile bağlanır:

| Panel pini | ESP32-S3 GPIO |
|---|---:|
| SCK | 1 |
| MOSI / SDA | 2 |
| CS | 10 |
| RS / DC | 11 |
| RES / RST | 12 |

Ekran yalnızca yazma yaptığı için MISO bağlantısı gerekmez. ILI9341 için
kullanılan GPIO 13 arka ışık çıkışı ST7565R panelinde kullanılmaz. İki ekran
seçeneği derleme zamanında seçilir; bu donanım yapılandırmasında ST7565R
etkindir.

GMG12864-06D paneli için 1/9 bias kullanan `ERC12864_ALT` başlatma dizisi
kullanılır. `setContrast(64)` U8g2 tarafından denetleyiciye 16 kontrast değeri
olarak iletilir; bu değer bağlı panelde okunabilir görüntü verdi.

ST7565R düzeni dikey, saat yönünün tersine 90° döndürülmüş olarak çizilir
(mantıksal alan 64×128 noktadır). Derleme ve host çizim sınırı testleri donanım
yönünü doğrulamaz; ilk açılışta panel yönünü ve okunabilirliğini cihaz üzerinde
kontrol edin.

ST7565R tamponu en fazla 10 Hz hızında gönderilir; görüntü değişmediyse SPI
aktarımı yapılmaz. Bağlı olmayan GPS ve Bluetooth simgeleri yanıp sönmeye devam
ettiğinden, bu durumlarda görüntü değiştikçe aktarım yapılır. SPI kaynaklı
gürültünün azaldığı gerçek cihazda ayrıca doğrulanmalıdır.
