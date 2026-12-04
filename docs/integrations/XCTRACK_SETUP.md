# XCTrack kurulumu

Varyo, Nordic UART BLE servisi üzerinden LK8EX1 vario satırı ve opsiyonel
cihaz GPS'inin RMC/GGA cümlelerini aktarır. XCTrack TX karakteristiğine
**notification** ile bağlanır. Ayrıntılı UUID ve JSON/ikili paket bilgisi
[BLE/Android rehberindedir](BLE_ANDROID.md).

## Telefonda bağlantı

1. GPS kullanılacaksa `VARIO_ENABLE_GPS=1` ile derlenmiş firmware'i yükleyin.
   Varsayılan PlatformIO ortamında GPS kapalıdır.
2. Aynı anda tek BLE merkezi bağlantısı kullanın. Varyo Android uygulaması
   cihaza bağlıysa bağlantıyı kesin; uygulamayı yalnız arka plana almak
   yeterli olmayabilir.
3. XCTrack'te Bluetooth harici sensör ekleyin ve `Vario-BLE` cihazını seçin.
   Menü adları sürüme göre değişebilir; klasik Bluetooth seri portu değil BLE
   GATT bağlantısı gerekir.
4. Sensör ayarlarında barometre kaynağını Vario-BLE olarak etkinleştirin.
   Cihaz GPS'ini kullanacaksanız GPS kaynağını da seçin; aksi halde telefon
   GPS'ini kullanabilirsiniz.
5. Bağlantı ve kullanılan sensör kaynağını XCTrack telemetri ekranında
   doğrulayın. XCTrack'in barometrik irtifa kalibrasyonunu kendi kalibrasyon
   ekranından yapın.

## Aktarılan veri

- **LK8EX1:** barometrik basınç Pa, dikey hız cm/s. İrtifa `99999`, sıcaklık
  `99`, pil `999` değerleri kullanılmayan alanlardır; irtifa referansını
  XCTrack yönetir.
- Basınç kullanılabilir değilse `999999`, dikey hız kullanılamıyorsa `9999`
  gönderilir. Örnek 500 ms'den eskiyse kullanılabilir vario olarak aktarılmaz.
- **GPS:** checksum'u doğru ve taze GP/GN RMC ve GGA satırları korunarak
  iletilir. Fix 3 saniyeden eskiyse, uydu sayısı 4'ten azsa veya HDOP
  `0 < HDOP <= 5` koşulunu sağlamıyorsa geçersiz RMC/GGA satırları gönderilir;
  eski konum geçerliymiş gibi tekrarlanmaz.
- GPS cümleleri yaklaşık 1 Hz, vario satırı yaklaşık 5 Hz hazırlanır. BLE MTU
  ve radyo yoğunluğu gerçek aktarım hızını düşürebilir.
- TX'te JSON indication ve NMEA notification aynı anda karıştırılmaz.
  XCTrack NMEA modu seçtiğinde JSON komut yanıtları bu akışta alınmaz.

## Sınırlar ve doğrulama

`startFlight`/`stopFlight` cihazdaki uçuş durumunu değiştirir; XCTrack
kalibrasyonunu yönetmez ve firmware'de kalıcı uçuş dosyası oluşturmaz.
XCTrack'in sensör ve kaynak tercihleri ekranda/uygulamada görünen irtifayı
etkileyebilir; cihazın kendi vario ses döngüsü bağımsızdır.

Host kontrolleri cümle oluşturma, checksum, GPS kaybı ve MTU parçalama
davranışlarını sınar; telefon + XCTrack + gerçek cihaz bağlantısını kanıtlamaz.
İlk saha kullanımından önce yerde basınç alımını, GPS fix kazanma/kaybetmeyi,
uygulamalar arası BLE geçişini ve ses çıkışını fiziksel olarak doğrulayın.
