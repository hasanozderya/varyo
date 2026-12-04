# Test ve cihaz doğrulama

Testler farklı güvence seviyeleri sağlar. Host kontrolleri üretim kodunun
belirli matematik, protokol, yapılandırma ve akış davranışlarını sınar; PlatformIO
derlemesi hedef firmware'in derlenebildiğini doğrular. Hiçbiri sensörlerin,
ekranın, radyonun veya ses devresinin gerçek kartta doğru çalıştığını tek başına
kanıtlamaz.

## Host kontrolleri

Depo kökünden çalıştırın:

```powershell
python test/host/run_host_checks.py
```

Komut; Python kontrollerini ve host üzerinde derlenen C++ kontrollerini sırayla
çalıştırır. Kapsamda IMU/vario hesabı, sensör ve ekran seçimi, BLE komutları,
Remote ID, XCTrack, güç düğmesi/uyku akışı, ses PCM ve basınç analiz araçları
bulunur. Paket ya da derleyici eksikliği hata olarak görünür; host testinin
başlamaması testlerin geçtiği anlamına gelmez.

### Bilinen host-suite engeli

Bu dokümantasyon güncellemesi sırasında komut, ilk iki Python kontrolünden
sonra `test/host/core_separation_checks.py` içinde duruyor. Bu kontrol,
`platformio.ini` dosyasında `[env:esp32-s3-devkitc-1-no-ble]` ortamını ve
`-DVARIO_ENABLE_BLE=0` bayrağını bekliyor; mevcut dosyada bu ortam yok.
Dolayısıyla sonraki host kontrollerinin bu çalıştırmada tamamlandığı
söylenemez. Test veya yapılandırma sorunu giderilene kadar başarısız sonucu
firmware hatası diye yorumlamayın; bu rehber kapsamı gereği burada yalnızca
durumu kaydeder.

## Firmware derlemesi

Varsayılan BLE etkin ortamı derleyin:

```powershell
pio run -e esp32-s3-devkitc-1
```

Derleme hedef kart/araç zinciri için derlenebilirliği gösterir; bağlı modül
algılamasını ve saha davranışını doğrulamaz. Kart, sensör, ekran ve özellik
seçimlerini derlemeden önce [donanım rehberinden](HARDWARE.md) ve
`src/hardware_config.h` dosyasından doğrulayın. Standart ortamda GPS kapalıdır.

## Yükleme ve seri tanılama

Kartı USB veri kablosuyla bağlayın. Portu PlatformIO cihaz listesinden seçin ve
yükleyin:

```powershell
pio run -e esp32-s3-devkitc-1 --target upload
pio device monitor
```

Seri hız varsayılanı `115200` baud'dur. Başlangıçta `Vario Task baslangic
teshisi` bölümündeki barometre `begin()`, IMU `begin()` ve kalibrasyon
durumlarını okuyun. BLE başlangıcı ve ses sürücüsü için ilgili modül mesajlarını
izleyin. Portu aynı anda kullanan başka seri monitörlerini kapatın.

## Kart üzerinde kabul kontrolü

İlk çalıştırmada, pervane/hareketli parçalardan ve uçuş testinden uzakta:

1. Besleme gerilimini ve kablolamayı kart/modül belgelerine göre kontrol edin.
   Enerji altındaki devrede kablo değiştirmeyin.
2. Başlangıç logunda seçili barometre ve IMU'nun beklenen model/adres ile
   algılandığını, ekranın veri gösterdiğini doğrulayın.
3. Vario değişimine ekranda tepki verildiğini ve düşük ses seviyesinde
   hoparlör çıkışını kontrol edin.
4. Telefonla BLE eşleşmesini, telemetriyi ve yalnızca ihtiyaç duyulan
   ayar/komutları doğrulayın. Detaylar [BLE rehberindedir](integrations/BLE_ANDROID.md).
5. GPS etkinleştirildiyse yalnızca açık alanda fix ve UART pinlerini doğrulayın;
   varsayılan pinlerin GPIO1/SPI çakışmasını unutmayın.
6. QNH ve ses ayarlarının yeniden başlatma sonrasında beklenen şekilde
   saklandığını kontrol edin. IMU kalibrasyonunu kararlı, yerde duran cihazda
   yapın; [kalibrasyon rehberindeki](CALIBRATION.md) saklama kurallarını izleyin.
7. Remote ID alım/yayın veya güç düğmesi gibi isteğe bağlı özellikleri yalnızca
   derleme ve donanım yapılandırmanız destekliyorsa ayrıca test edin.

Uçuşa elverişlilik, yasal uygunluk veya güvenlik sertifikası bu kontrollerin
sonucu olarak varsayılmamalıdır.

## İlgili rehberler

- [Başlangıç ve derleme](GETTING_STARTED.md)
- [Sorun giderme](TROUBLESHOOTING.md)
- [Analiz ve kalibrasyon araçları](tools/README.md)
