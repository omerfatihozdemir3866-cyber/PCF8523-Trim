# PCF8523Trim

[English](README.md) · [Üretici belgesi](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) · [Örnek kod](examples/QuickStart/QuickStart.ino)

Mevcut ayarı ve ölçülen ppm değerini kullanarak iki kalibrasyon modu için öneri hesaplar. İleri giden saat için pozitif ppm gir. Örnekteki 10 ppm yapay bir değerdir. Örnek çipe yazmaz. Gerçek ölçümle ayar uyguladıktan sonra sapmayı yeniden ölç.

**Deneysel 0.3.3.** Yazmaçlar yazılımla taklit edildi. Fiziksel PCF8523 testi henüz yapılmadı.

**PCF8523 yedek pili.** Tek saatli örneklerde başlangıçta pil geçiş modu okunur. Uygun pil ve bağlantıyı doğruladıktan sonra standart geçiş için örneğin başındaki `ENABLE_PCF8523_BACKUP` değerini `true` yap. Varsayılan `false` mevcut ayarı korur. Seri monitör uyarılarını kontrol et. Ayarın okunması pilin sağlam olduğunu kanıtlamaz. Ana beslemeyi kesip internet kapalıyken saatin ilerlediğini doğrula.

**Yerel saat.** Modülde UTC saklanır. Saati yazdıran örnekler yerel saati, yanında UTC ile gösterir: `2026-12-20 18:00:00 (UTC 2026-12-20 15:00:00)`. Saat farkını kodun başındaki `UTC_OFFSET_MINUTES` satırından dakika olarak ayarla. Varsayılan 180'dir (Türkiye, UTC+3). Yalnızca UTC için 0 yaz. Yaz saati uygulanan ülkelerde değeri elle değiştirmek gerekir.

## Telefonla Wi-Fi kurulumu

1. Yalnızca [PhoneSetup örneği](examples/PhoneSetup/PhoneSetup.ino) için Arduino Kütüphane Yöneticisi'nden **WiFiManager** (tzapu, 2.0.17) kur. Yüklemeden önce modülü ve pinleri doğrula. Bu örnek NTP yanıtından sonra RTC'ye UTC yazar.
2. Seri monitörü 115200 baud ile aç ve kartı yeniden başlat. Kayıtlı ağa bağlanamazsa seri monitördeki `RTC-Clock-Setup-…` ağına telefonla katıl. Aynı ekranda yazan geçici anahtarı kullan. Telefon internet olmadığı için uyarırsa bağlı kal.
3. Sayfa açılmazsa [192.168.4.1](http://192.168.4.1/) adresini aç. TR / EN ile dili seç. 2,4 GHz ağını seçip parolanı gir ve **Bağlan** düğmesine dokun. Bilgiler ESP32'de saklanır. Ev ağının şifresi kaynak koduna yazılmaz.
4. Kurulum süresi 180 saniyedir. Gerekirse kartı yeniden başlat. Geçerli RTC saati portal açıkken ve internet yokken okunur. Seri çıktıyı paylaşma. Telefonla kurulum henüz fiziksel kart üzerinde denenmedi.
5. Portal kapandığında veya bağlantı kesildiğinde PhoneSetup kayıtlı ağı hemen, ardından 30 saniyede bir dener. Portal açıkken ek deneme yapmaz. Ağ kaydı yoksa kurulum için kartı yeniden başlat.

## Kurulum ve kullanım

1. Arduino IDE'de ESP32 kart paketinin 3.x sürümünü kullan. [ZIP dosyasını](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/archive/refs/tags/v0.3.3.zip) indir ve Taslak → Kütüphane Ekle → .ZIP Kütüphanesi Ekle adımlarını izle.
2. PCF8523 modelini kart üzerindeki işaretten doğrula. Tek başına 0x68 adresi yeterli değildir. SDA, SCL, ortak GND, güç ve sinyal seviyelerini modülün belgesine göre kontrol et. ESP32 sinyal uçlarına doğrudan 5 V bağlama.
3. QuickStart örneğini aç. Seri monitörde 115200 baud seç. Dönüş değerlerini kontrol et.

## Otomatik saat eşitleme (0.3.3)

[AutoSync örneği](examples/AutoSync/AutoSync.ino) tek başına çalışır. QuickStart eski davranışını korur. Wi-Fi ayarlarını yalnızca kendi kopyana gir. Boş bırakırsan sadece RTC kullanılır. Kartın saatini değiştirmeden önce modül modelini doğrula.

- `#include <PCF8523TrimTime.h>` ve `pcf8523trim_time::AutoClock clockService;` kullan. `Wire.begin()` sonrasında döngüde `clockService.poll(WiFi.status() == WL_CONNECTED)` çağır. Wi-Fi bağlantısını uygulama yönetir.
- Açılışta ağ yoksa çalışan RTC'den ESP32 saatini kurar. `read(t)` her zaman modülü okur. Yedek güç ve geçerli tarih gerekir. Durmuş veya geçersiz saati kullanmaz.
- İlk başarılı NTP yanıtında ve sonrasında 6 saatte bir UTC yazar (2000–2099, 24 saat biçimi). Yazmayı geri okuyarak doğrular. NTP başarısızsa RTC değişmez ve 5 dakika sonra tekrar dener. Ağ yoksa geçersiz RTC için tekrar süresi 30 saniyedir.
- `lastSample(s)` son düzeltme öncesindeki ölçümü verir. `s.hasDrift` doğruysa `s.ppm` ve `s.secondsPerDay` kullanılabilir. Pozitif değer saatin ileri gittiğini gösterir. Başlangıç ölçümü bellektedir ve yeniden başlatmada silinir. Ağ gecikmesi sonucu etkiler.
- Tek bir görev ve tek bir ESP32 SNTP yöneticisi kullan. Eşitleme sırasında çağrı ağ için varsayılan 8 saniyeye ek olarak RTC işlemleri için birkaç saniye bekleyebilir. Gerçek donanım ve canlı ağ testleri bekliyor.

Yedek pil modu otomatik açılmaz. Uygun beslemeyle `I2cClock::enableStandardBackup()` kullanılabilir.
