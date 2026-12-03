# Remove Fixed Filter Settings from Android

> Superseded by [2026-12-03-android-single-current-protocol.md](./2026-12-03-android-single-current-protocol.md), which includes the approved current-firmware-only scope.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Android uygulamasından firmware’de sabitlenmiş filtre ayarlarını tamamen kaldırmak ve yalnız gerçek değiştirilebilir ayarları gönderilen JSON’a bırakmak.

**Architecture:** Firmware’de `TunablesStore::fixedTuning()` tarafından sabitlenen alanlar tek karşılaştırma kaynağıdır. Android `VarioSettings` modelinden bu alanları çıkarmak, ayar dialogunun bunları state alanı olarak tutmasını engellemek ve `setSettings` gövdesini yalnız runtime alanlarla sınırlandırmak gerekir. Firmware okumayı ve sabit ayar doğrulamasını değiştirmeyiz.

**Tech Stack:** Dart/Flutter, Android BLE uygulaması, firmware C++/Arduino BLE protokolü.

**Spec:** Bu oturumdaki açık gereksinim: “NVS’ye yazılması silinen filtre ayarlarını Android’de de kaldır; eşleşmeyenleri sil.”

## Global Constraints

- Sabit filtreler firmware kaynak kodundan gelmelidir; Android’de varsayılan değerler kullanılmadan kaldırılmalıdır.
- `alpha`, `kfA`, `kfAB`, `kfBaro`, `kAdapt`, `deadband`, `climbMax`, `sinkAlarm` Android `setSettings` gövdesine gönderilmemelidir.
- `qnh` ve diğer gerçekten runtime ayarları korunmalıdır.
- Eski firmware ile uyumluluk bozulmamalıdır.

## Review Focus

- Sabit alanlar hala JSON’a ekleniyor olabilir; `VarioSettings.toJson()` test edilmelidir.
- Sabit alanlar dialog state’inde oluşturuluyorsa kaydetme sırasında null/controller hatası olabilir; dialog save test edilmelidir.
- Legacy firmware sabit alanları geri döndürüyorsa model bunları sadece yok saymalıdır; test edilmelidir.
- Runtime IMU, ses ve irtifa alanları gönderilmeli; yanlışlıkla silinmemelidir.
- Yeni JSON’ın firmware’de accepted alan listelerine uygunluğu doğrulanmalıdır.

---

### Task 1: Android settings modelinde sabit filtreleri kaldır

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\models\vario_settings.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\device_protocol_test.dart`

**Interfaces:**
- `VarioFusionSettings` yalnız `qnh` ve `imuEnabled` değiştirilebilir alanlarını taşımalıdır.
- `VarioAudioSettings` yalnız runtime alanları taşımalıdır; sabitleri legacy JSON’dan okuyup state’e koymamalıdır.
- `VarioSettings.toJson()` yalnız firmware’e gönderilebilen runtime alanları döndürmelidir.

- [ ] **Step 1: Sabit alanların JSON’a girmediğini doğrulayan test ekle**

`C:\Users\ozder\StudioProjects\vario_ble\test\device_protocol_test.dart` içine modern/legacy JSON’dan oluşturulan ayarlar için şu assertion’ları ekle:

```dart
expect(json.containsKey('alpha'), isFalse);
expect(json.containsKey('kfA'), isFalse);
expect(json.containsKey('kfAB'), isFalse);
expect(json.containsKey('kfBaro'), isFalse);
expect(json.containsKey('kAdapt'), isFalse);
expect(json['audio']!.containsKey('deadband'), isFalse);
expect(json['audio']!.containsKey('climbMax'), isFalse);
expect(json['audio']!.containsKey('sinkAlarm'), isFalse);
```

- [ ] **Step 2: Testi çalıştır; yeni assertion’ın henüz başarısız olduğunu doğrula**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/device_protocol_test.dart`

Expected: sabit alanlar hâlâ JSON’a eklendiği için test FAIL eder.

- [ ] **Step 3: Modeli fixed alanları okumadan/taşımadan sadeleştir**

`VarioFusionSettings` ve `VarioAudioSettings` sınıflarından fixed alanları kaldır. Legacy JSON’daki fixed anahtarları görmezden gel. `toJson()`’da sabitleri kesinlikle ekleme; runtime alanlar şunlar kalmalı:

- fusion: `qnh`, `imuEnabled` yalnız firmware destekliyorsa
- audio: `toneMin`, `toneMax`, `sinkTone`, ve `advanced == true` ise mevcut runtime alanlar

- [ ] **Step 4: Model testini yeniden çalıştır**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/device_protocol_test.dart`

Expected: test PASS eder.

### Task 2: Ayar dialogundan sabit filtre state/controller’larını kaldır

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ui\widgets\settings_dialog.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\device_protocol_test.dart`

**Interfaces:**
- Dialog sadece `VarioSettings` tarafından sağlanan runtime alanlar için controller oluşturacaktır.
- Kaydetme fixed alanları yeniden oluşturmayacaktır.

- [ ] **Step 1: Widget testte sabit filtre kontrolü olmadığını doğrula**

Mevcut settings dialog widget testini `C:\Users\ozder\StudioProjects\vario_ble\test\` altında bul veya ekle. Fixed alan adlarının (`alpha`, `kfA`, `kfAB`, `kfBaro`, `kAdapt`, `deadband`, `climbMax`, `sinkAlarm`) widget metni olarak bulunmadığını `find.textContaining` ile doğrula.

- [ ] **Step 2: Dialog init/save alanlarını model değişimine göre güncelle**

Sabit fusion/audio değerlerini `_fields` state’inde oluşturan/saveden satırları kaldır veya olmadan çalışacak biçime getir. `save()` içinde fixed alanlara `value('alpha')`, `value('kfA')`, `value('kfAB')`, `value('kfBaro')`, `deadband`, `climbMax`, `sinkAlarm` erişimini kaldır.

- [ ] **Step 3: Dialog widget testini ve model testini çalıştır**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/device_protocol_test.dart`

Expected: fixed alanlar için JSON veya controller erişimi bulunmamalı; test PASS eder.

### Task 3: Firmware/protokol odaklı tam doğrulama

**Files:**
- Verify: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\tunables.cpp`
- Verify: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\tunables.h`
- Verify: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\ble_commands.cpp`

- [ ] **Step 1: Sabit alan listesiyle firmware karşılaştırmasını tekrar doğrula**

`TunablesStore::fixedTuning()` alanlarıyla modelde kaldırılan sekiz alanı karşılaştır. Bu liste tam eşleşmelidir:

- `alpha`
- `kfA`
- `kfAB`
- `kfBaro`
- `kAdapt`
- `deadband`
- `climbMax`
- `sinkAlarm`

- [ ] **Step 2: Android testlerini çalıştır**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test`

Expected: tüm testler PASS eder.

- [ ] **Step 3: Firmware test/build sonucu kontrolü**

Firmware projesinde mevcut PlatformIO test/build komutunu kullan. Örnek:

Run: `cd C:\Users\ozder\Documents\PlatformIO\Projects\varyo && pio run`

Expected: firmware build başarılıdır ve protokol değişmez.
