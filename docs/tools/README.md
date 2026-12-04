# Araçlar

Bu araçlar geliştirme ve kontrollü ölçüm içindir; uçuş veya donanım arızası
teşhisi yerine geçmez.

## Basınç akışı analizörü

- [Kullanım ve yorumlama rehberi](PRESSURE_ANALYZER.md)
- [Arayüz uygulaması](../../tools/vario_pressure_analyzer.py)
- [Python bağımlılıkları](../../tools/requirements-vario-analyzer.txt)

Araç cihazın mevcut `@VARIO` seri akışını okur; cihaza komut göndermez. Seri
portu başka bir monitör kullanıyorsa önce onu kapatın.

## İvmeölçer altı-yüz kalibrasyonu

- [Kalibrasyon aracı](../../tools/calibrate_accel.py)
- [IMU seçimi ve eksen bilgisi](../hardware/IMU_SELECTION.md)
- [Kalibrasyon değerlerinin saklanması](../CALIBRATION.md)

Araç, seçili BMX160'dan `@IMU_AXIS` örneklerini `115200` baud üzerinden alır.
Her yüz için cihaz sert ve düz zeminde hareketsiz tutulmalıdır. Çıktı NVS'ye
yazılmaz; `ImuFusionConfig` içindeki düzeltmeler için üretilir. Seri port
seçeneği zorunludur:

```powershell
python tools/calibrate_accel.py --port COM5
```

Araç `pyserial` ister; analizör için listelenen bağımlılıklar dosyası bunu da
içerir. Firmware'deki eksen terslemeleri etkinse eşleşen `--invert-ax`,
`--invert-ay` veya `--invert-az` seçeneğini kullanın. Sonuçları kaydetmeden
önce [IMU rehberindeki](../hardware/IMU_SELECTION.md) eksen yönleriyle
karşılaştırın.
