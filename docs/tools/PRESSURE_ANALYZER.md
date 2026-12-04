# Vario basınç dalgalanma analizörü

## Kurulum

Depo kökünden, proje için ayrı bir Python sanal ortamı oluşturun ve araç
bağımlılıklarını bu ortama kurun:

```powershell
python -m venv .venv
.venv\Scripts\python.exe -m pip install -r tools\requirements-vario-analyzer.txt
```

## Çalıştırma

Cihazı USB üzerinden bağlayın. Uygulama mevcut tek yönlü `@VARIO` akışını okur
ve cihaza komut göndermez. Başka seri monitörleri aynı anda portu
kullanmamalıdır.

```powershell
.venv\Scripts\python.exe tools\vario_pressure_analyzer.py
```

Varsayılan seri ayar `115200` baud'dur. Firmware'in varsayılan
`SERIAL_CSV_HZ` değeri 50 Hz'dir. Uygulama ham zaman damgasından gerçek
örnekleme hızını ve saat sapmalarını hesaplar.

## Kullanım

- Port ve baud'u seçip **Bağlan** düğmesine basın.
- Basınç grafiği son 30 saniyeyi gösterir.
- Analiz arka planda çalışır ve saniyede en fazla bir kez güncellenir.
- Eksik örnek veya dengesiz zamanlama için görünür veri kalitesi uyarıları
  gösterilir.
- Kontrollü kayıt için **CSV Kaydet** düğmesini kullanın.

## Sonuçları yorumlama

50 Hz telemetri teorik olarak yaklaşık 25 Hz'e kadar bant analizi yapabilir.
Gerçek sınırı barometrenin ODR'i ve seri akışında atlanan kayıtlar belirler.
Yeterli örnek penceresi veya zaman damgası sürekliliği yoksa araç spektral
sonucu geçersiz işaretler.

Spektral ve korelasyon bulguları veri gözlemidir; tek başına fiziksel kök
nedenin kanıtı değildir. Sıcaklık veya ivme korelasyonu nedensellik göstermez.
Fiziksel nedenleri ayırmak için sabit masa, sıcaklık ısınması, hava akışı
izolasyonu ve olası ses kaynaklarının ayrı ayrı sınandığı karşılaştırmalı
kayıtlar gerekir.
