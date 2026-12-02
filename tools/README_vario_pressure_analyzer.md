# Vario Basınç Dalgalanma Analizörü

## Kurulum

Varsa mevcut sanal ortamı kullanın ve paketleri proje ortamına kurun:

```powershell
python -m venv .venv
.venv\Scripts\python.exe -m pip install -r tools\requirements-vario-analyzer.txt
```

## Çalıştırma

Cihazı USB üzerinden bağlayın. Uygulama mevcut tek yönlü `@VARIO` akışını okur ve
cihazına komut göndermez.

```powershell
.venv\Scripts\python.exe tools\vario_pressure_analyzer.py
```

Varsayılan seri ayar 115200 baud'dur. Firmwarın başlangıçtaki `SERIAL_CSV_HZ`
değeri 50 Hz'dir. Uygulama, ham zaman damgasını kullanarak gerçek örnekleme
hızını ve saat sapmalarını hesaplar.

## Kullanım

- Port ve baud seçip **Bağlan** düğmesine basın.
- Basınç grafiği son 30 saniyeyi gösterir.
- Analiz işi arka planda çalışır ve saniyede en fazla bir kez güncellenir.
- Eksik örnekler veya dengesiz zamanlama için görünür veri kalitesi uyarıları
  üretir.
- Spektral ve korelasyon bulguları kanıt olarak gösterilir; fiziksel kök neden
  olarak otomatik iddia edilmez.
- Kontrollü kayıt almak için **CSV Kaydet** düğmesini kullanın.

## Güvenilir Yorumlama

50 Hz telemetri teorik olarak yaklaşık 25 Hz'e kadar bant analizi yapabilir.
Ancak gerçek barometre ODR'i ve seri akışındaki atlanan kayıtlar bu sınırı
belirler. Uygulama, yeterli olmayan pencereyi veya timestamp gap'ini spektral
sonuç vermeyecek şekilde işaretler.

Fiziksel neden doğrulaması için sabit masa, sıcaklık ısınması, hava akışı
izolasyonu ve sesli cihazların ayrı ayrı test edildiği karşılaştırmalı kayıtlar
gereklidir. Sıcaklık veya ivme korelasyonları nedensellik anlamına gelmez.
