# IMU seçimi

Genel kalibrasyon ve kalıcı ayar davranışı için
[kalibrasyon rehberine](../CALIBRATION.md) bakın.

Takılı IMU'yu `src/hardware_config.h` içindeki `VARIO_IMU_TYPE` satırından seçin:

```cpp
#define VARIO_IMU_TYPE IMU_MPU6050
```

Desteklenen seçenekler ve varsayılan I2C adresleri:

| Seçenek | Varsayılan adres | Alternatif adres |
|---|---:|---:|
| `IMU_MPU6050` | `0x68` | `0x69` |
| `IMU_LSM6DS3` | `0x6A` | `0x6B` |
| `IMU_LSM6DS3TR` | `0x6A` | `0x6B` |
| `IMU_LSM6DSOX` | `0x6A` | `0x6B` |
| `IMU_BMI160` | `0x68` | `0x69` |
| `IMU_BMX160` (seçim değeri `8`) | `0x68` | `0x69` |
| `IMU_BMI270` | `0x68` | `0x69` |
| `IMU_BNO055` | `0x28` | `0x29` |

`IMU_BMX160`, BMI160 çekirdeğini kullanan BMX160 modülleri için ayrı seçim
değeridir (`8`). BMI160 register sürücüsünü ve I2C adreslerini kullanır; ek bir
BMX160 sürücüsü oluşturulmaz. Kalibrasyon kaydı `VARIO_IMU_TYPE` değerine göre
ayrı tutulur. Sürücü BMI160 için `0xD1`, BMX160 için `0xD8` chip ID değerini
kabul eder.

Örneğin BMX160 modülü `0x69` adresindeyse adresi açıkça seçin:

```cpp
#define VARIO_IMU_TYPE IMU_BMI160
#define VARIO_IMU_ADDRESS 0x69
```

Tüm sürücüler ivmeyi `g`, jiroskobu `°/s` cinsinden ortak füzyon katmanına
aktarır. İvmeölçerin yapılandırılmış aralığı ve ham sayım ölçeği sensöre göre
değişir:

| Sensör | İvme aralığı | Ölçek | Yapılandırma |
|---|---:|---:|---|
| MPU6050 | ±8 g | 4096 count/g | `ACCEL_CONFIG (0x1C)=0x10` |
| LSM6DS3 / LSM6DS3TR-C / LSM6DSOX | ±8 g | 0.000244 g/count | `CTRL1_XL (0x10)=0x4C` (104 Hz ODR) |
| BMI160 / BMX160 | ±4 g | 8192 count/g | `ACC_CONF (0x40)=0x29` 200 Hz ODR; `ACC_RANGE (0x41)=0x05` aralığı seçer |
| BMI270 | ±8 g | 4096 count/g | Sürücü yapılandırması: 100 Hz ODR, ±8 g |
| BNO055 | ±8 g | 980.665 count/g | `ACC_CONFIG (0x08)=0x0E` |

BMI160/BMX160'da `0x40=0x29` ivmeölçer örnekleme hızını 200 Hz olarak seçer;
100 Hz füzyon görevi en son hazır örneği okur, ara örnekler FIFO'da tutulmaz.
±4 g aralığını ayrı `0x41=0x05` register'ı seçer. ±500 °/s jiroskop aralığı
tüm sürücülerde korunur. BNO055, cihazın kendi yönelim sonucunu kullanmaz;
projenin mevcut yönelim ve Kalman zincirine ham AMG ivme/jiroskop verisi verir.

Sabit ivmeölçer offset ve scale katsayıları
[`ImuFusionConfig`](../../src/imus/ImuFusion.h) içindeki `accelOffsetG` ve
`accelScale` değerleridir; ölçüp config'e girin. Bu değerler aktif fusion
ölçümlerinde uygulanır, NVS'ye kaydedilmez.

Üç eksenin offset ve scale değerlerini altı sabit yüz konumundan hesaplamak
için [`tools/calibrate_accel.py`](../../tools/calibrate_accel.py) aracını
kullanın. Araç 115200 baud üzerinden `@IMU_AXIS` akışındaki ham sayaçları okur;
`DEBUG_AXIS=1` derlemesi gerekir. Script cihazı her eksenin iki yönü yukarı
bakacak şekilde sırayla konumlandırmanızı ister ve sonuçları config'e kopyalanacak
satırlar olarak verir. `pyserial` kurulu Python ortamında
`python tools\calibrate_accel.py --port COM5` komutuyla çalıştırın; COM5'i
cihazın seri portuyla değiştirin. Araç ham sensör eksenlerinde hesaplanan
katsayıları firmware'in kullandığı fusion eksenlerine dönüştürür. Varsayılan
`INVERT_AX/AY/AZ=0` değerlerini kullanır; firmware'de bu bayraklardan biri
`1` ise komuta sırasıyla `--invert-ax`, `--invert-ay` veya `--invert-az`
ekleyin. Çıktıda gösterilen bayrakların cihazın derlemesiyle eşleştiğini
doğrulayın. Seri portu kullanan başka bir terminali kapatın.
Aracın eski sürümünden doğrudan kopyalanan sensör ekseni katsayılarını yeniden
hesaplayın; bunlar firmware'in fusion ekseni katsayılarıyla aynı değildir.

Uygulamadaki zemin kalibrasyonu, sabit örneklerden üç eksenli gyro bias'ını
hesaplar ve bias'larla kalibrasyon sıcaklığını her sensör tipi için ayrı NVS
kaydına yazar. Açılışta seçili olmayan bilinen sensörlerin kalibrasyon kayıtları
silinir; seçili sensörün kaydı ve diğer NVS alanları korunur. Sensör
değiştirilirse önceki sensöre dönüldüğünde yeniden yer kalibrasyonu gerekir.
İvme normu kalibrasyon örneklerini doğrulamak için kullanılır;
norm sapması kalıcı kayda yazılmaz. Yeni sürüm v5 kaydı yalnızca gyro bias'ları
ve sıcaklığı içerir. Önceki v4 kayıtları da okunur; eski ivme norm sapması yok
sayılır. Sensör değişince yalnız o sensörün kaydı yüklenir. Geçerli kayıt
yoksa gyro düzeltmesi sıfırdan başlar; IMU başlangıcı hazır olana kadar
barometrik vario kullanılır.

Sıcaklık her IMU okumasında ölçülür; sıcaklığa bağlı bias kompanzasyonu
yapılmaz. Kaydedilen kalibrasyon sıcaklığından 10°C'den fazla sapma sıcaklık
kontrolünü geçersiz kılar, ancak mevcut füzyon yolunu tek başına kapatmaz.
Açılışta bir saniyelik sakin örneklerden yönelim, kütleçekimi tabanı ve gyro
residual'ı hesaplanır; hareket varsa barometre hazır olduğunda vario ve sesi
çalışır, IMU ise sakin örnekleri bekler. Başlangıç kalibrasyonu yalnızca
RAM'de tutulur ve her açılışta tekrarlanır. Ayrıntılar
[kalibrasyon rehberindedir](../CALIBRATION.md).

BMI270 açılışta Bosch yapılandırma dosyasına ihtiyaç duyduğu için PlatformIO,
bu dosyayı içeren SparkFun BMI270 Arduino paketini bağımlılık olarak indirir.

Ortak kalibrasyon ve NVS işlemleri `src/imus/imu.cpp/.h` içindedir.
LSM6DS3, LSM6DS3TR-C ve LSM6DSOX ortak register yapıları nedeniyle
`lsm6ds_family.cpp/.h` içinde birleştirilmiştir. Başlatma ve veri yapısı farklı
olan MPU6050, BMI160, BMI270 ve BNO055 ayrı sürücülerde kalır.
