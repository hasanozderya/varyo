# Remote ID

Firmware, BLE Legacy OpenDroneID servis verisi için alım ve deneysel yayın
yolları içerir. Bu işlev resmî UAS Remote ID uygunluğu, sertifikasyon veya
mevzuata uyum iddiası taşımaz. BLE 5 Extended Advertising ve Wi-Fi NAN
taşımaları desteklenmez.

## Varsayılanlar ve sınırlar

- Alım varsayılan olarak açıktır; yayın kapalıdır.
- Alıcı taraması kaynakta NimBLE'e özgü API'lerle uygulanır. Derleme bu yolu
  etkinleştirmiyorsa tarama yapılmaz; `getRemoteId.scanning` ve `scanError`
  gerçek çalışma durumunu gösterir.
- En fazla 16 hedef izlenir. Hedef kaydı 30 saniye görülmezse düşürülür;
  konumu 10 saniye içinde güncellenmemişse geçerli konum sayılmaz.
- Yakınlık sayımı ve ekrandaki uyarı işareti için kendi cihazında geçerli GPS
  fix'i, güncel barometre ölçümü ve geçerli hedef basınç irtifası gerekir.
  Hedef yerde bildiriliyorsa yakınlık hesabına alınmaz. Yatay ve düşey sınırlar
  ayarlanır.
- Düşey karşılaştırma basınç irtifalarıyla yapılır; arazi yüksekliği veya
  engel açıklığı hesabı değildir.
- Tarama ve yayın sonucu radyo yığınına, antene, çevreye ve yayın yapan
  cihazların beacon sıklığına bağlıdır. Hedef bulunmaması çevrede hedef
  olmadığına dair kanıt değildir.

Varsayılan ayarlar: `aircraftType=6`, yakınlık uyarıları açık, yatay sınır
500 m ve düşey sınır 100 m. Ayar aralıkları: aircraft type 1–15, yatay sınır
50–5000 m, düşey sınır 20–1000 m. Ayarlar `vario/remoteId` NVS kaydında
saklanır.

## BLE komutları ve durum

Komutlar kimliği doğrulanmış BLE RX üzerinden gönderilir. Ayrıntılı bağlantı
ve yanıt çerçevesi [BLE/Android protokol rehberindedir](integrations/BLE_ANDROID.md).

```json
{"id":1,"cmd":"getRemoteId"}
{"id":2,"cmd":"setRemoteId","params":{"receive":true,"transmit":false,"proximityAlerts":true,"distanceM":500,"verticalM":100}}
```

Yanıt `transport=ble4_legacy`, `experimentalBroadcast`, `scanning`,
`broadcasting`, `gpsReady`, `storageOk`, `scanError`,
`broadcastError`, alınan paket/düşürülen paket sayısı, hedef/nearby sayıları
ve geçici `identity` alanını içerebilir. `status.capabilities` firmware'in
alım/yayın ve taşıma kapsamını bildirir; gerçek radyo durumunu `getRemoteId`
yanıtından okuyun. İstemci `0007` karakteristiğine read/notify ile abone
olabilir.

## `0007` karakteristiği

Karakteristik UUID'si
`6e400007-b5a3-f393-e0a9-e50e24dcca9e`'dir. Bildirimler 20 bayttır. İlk
kontrol çerçevesi her saniye yinelenir:

| Bayt | İçerik |
|---:|---|
| 0 | Çerçeve sürümü `1` |
| 1 | `255` — kontrol çerçevesi |
| 2–5 | Ayrılmış, `0` |
| 6 | Bit alanı: alım, tarama, yayın ayarı, yayın etkin, GPS hazır, depolama hazır, yakınlık uyarısı etkin |
| 7 | Geçerli konumlu hedef sayısı |
| 8 | Yakındaki hedef sayısı |
| 9 | Aircraft type |
| 10–13 | Cihaz uptime, uint32 ms, little-endian |
| 14–15 | Tarama/yayın hata göstergeleri |
| 16–17 | Yatay sınır, metre |
| 18–19 | Düşey sınır, metre |

Hedef çerçevesi:

| Bayt | İçerik |
|---:|---|
| 0 | Çerçeve sürümü `1` |
| 1 | Hedef slotu |
| 2–3 | uint16 sıra numarası, little-endian |
| 4 | Parça indeksi, 0–4 |
| 5 | Toplam parça: `5` |
| 6–19 | Hedef kaydının 14 baytı |

Her hedef beş çerçeveyle taşınır. İstemci parçaları slot ve sıra numarasına
göre birleştirmeli; eksik veya farklı sıraya ait parçaları kullanmamalıdır.

Birleştirilmiş kayıt: adres (0–5), ID türü (6), aircraft type (7), durum (8),
RSSI (9), hedef görülme yaşı uint16 (10–11), konum yaşı uint16 (12–13), bit0
kimlik geçerli/bit1 konum geçerli bayrakları (14), yükseklik referansı (15),
enlem int32 ×10⁷ (16–19), boylam int32 ×10⁷ (20–23), ardından barometrik,
jeodezik ve yükseklik alanları ile yatay hız/yön/düşey hız için beş float32
(24–47), 20 bayt ID (48–67), adres türü (68) ve ayrılmış sıfır bayt (69).
Çok baytlı sayılar little-endian'dır.

## Deneysel yayın

Yayın için her açılışta üç saniyeden yeni, geçerli ve sıfır olmayan GPS
konumu ile açıkça etkinleştirilmiş `transmit` ayarı gerekir. Ayar kalıcı
kayda yazılsa da yayın izni yeniden başlatmada kapalı başlar; cihaz konumunu
sessizce yeniden yayımlamaya başlamaz. Her açılışta rastgele oturum kimliği
oluşturulur; kalıcı seri numarası kullanılmaz. Varsayılan aircraft type 6'dır.

Yayın, 31 baytlık BLE Legacy advertising servis verisiyle OpenDroneID Basic ID,
Location ve Self ID mesajlarını döngüsel olarak taşır. Bu deneysel yayın bir
sertifikalı Remote ID vericisi değildir. Yerel mevzuata uygunluk ve uçuş
öncesi izin kullanıcı sorumluluğundadır; belirsizlikte yayını etkinleştirmeyin.
