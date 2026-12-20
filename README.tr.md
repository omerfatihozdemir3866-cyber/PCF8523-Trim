# PCF8523Trim

[English](README.md) Â· [Ãœretici belgesi](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) Â· [Ã–rnek kod](examples/QuickStart/QuickStart.ino)

Mevcut ayarÄ± ve Ã¶lÃ§Ã¼len ppm deÄŸerini kullanarak iki kalibrasyon modu iÃ§in Ã¶neri hesaplar. Ä°leri giden saat iÃ§in pozitif ppm gir. Ã–rnekteki 10 ppm yapay bir deÄŸerdir. Ã–rnek Ã§ipe yazmaz. GerÃ§ek Ã¶lÃ§Ã¼mle ayar uyguladÄ±ktan sonra sapmayÄ± yeniden Ã¶lÃ§.

**Deneysel 0.2.0.** YazmaÃ§lar yazÄ±lÄ±mla taklit edildi. Fiziksel PCF8523 testi henÃ¼z yapÄ±lmadÄ±.

## Kurulum ve kullanÄ±m

1. Arduino IDE'de ESP32 kart paketinin 3.x sÃ¼rÃ¼mÃ¼nÃ¼ kullan. [ZIP dosyasÄ±nÄ±](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/archive/refs/tags/v0.2.0.zip) indir ve Taslak â†’ KÃ¼tÃ¼phane Ekle â†’ .ZIP KÃ¼tÃ¼phanesi Ekle adÄ±mlarÄ±nÄ± izle.
2. PCF8523 modelini kart Ã¼zerindeki iÅŸaretten doÄŸrula. Tek baÅŸÄ±na 0x68 adresi yeterli deÄŸildir. SDA, SCL, ortak GND, gÃ¼Ã§ ve sinyal seviyelerini modÃ¼lÃ¼n belgesine gÃ¶re kontrol et. ESP32 sinyal uÃ§larÄ±na doÄŸrudan 5 V baÄŸlama.
3. QuickStart Ã¶rneÄŸini aÃ§. Seri monitÃ¶rde 115200 baud seÃ§. DÃ¶nÃ¼ÅŸ deÄŸerlerini kontrol et.

## Otomatik saat eşitleme (0.2.0)

[AutoSync örneği](examples/AutoSync/AutoSync.ino) tek başına çalışır. QuickStart eski davranışını korur. Wi-Fi ayarlarını yalnızca kendi kopyana gir. Boş bırakırsan sadece RTC kullanılır. Kartın saatini değiştirmeden önce modül modelini doğrula.

- `#include <PCF8523TrimTime.h>` ve `pcf8523trim_time::AutoClock clockService;` kullan. `Wire.begin()` sonrasında döngüde `clockService.poll(WiFi.status() == WL_CONNECTED)` çağır. Wi-Fi bağlantısını uygulama yönetir.
- Açılışta ağ yoksa çalışan RTC'den ESP32 saatini kurar. `read(t)` her zaman modülü okur. Yedek güç ve geçerli tarih gerekir. Durmuş veya geçersiz saati kullanmaz.
- İlk başarılı NTP yanıtında ve sonrasında 6 saatte bir UTC yazar (2000–2099, 24 saat biçimi). Yazmayı geri okuyarak doğrular. NTP başarısızsa RTC değişmez ve 5 dakika sonra tekrar dener. Ağ yoksa geçersiz RTC için tekrar süresi 30 saniyedir.
- `lastSample(s)` son düzeltme öncesindeki ölçümü verir. `s.hasDrift` doğruysa `s.ppm` ve `s.secondsPerDay` kullanılabilir. Pozitif değer saatin ileri gittiğini gösterir. Başlangıç ölçümü bellektedir ve yeniden başlatmada silinir. Ağ gecikmesi sonucu etkiler.
- Tek bir görev ve tek bir ESP32 SNTP yöneticisi kullan. Eşitleme sırasında çağrı ağ için varsayılan 8 saniyeye ek olarak RTC işlemleri için birkaç saniye bekleyebilir. Gerçek donanım ve canlı ağ testleri bekliyor.

Yedek pil modu otomatik açılmaz. Uygun beslemeyle `I2cClock::enableStandardBackup()` kullanılabilir.
