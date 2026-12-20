# PCF8523Trim

[English](README.md) · [Üretici belgesi](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) · [Örnek kod](examples/QuickStart/QuickStart.ino)

Mevcut ayarı ve ölçülen ppm değerini kullanarak iki kalibrasyon modu için öneri hesaplar. İleri giden saat için pozitif ppm gir. Örnekteki 10 ppm yapay bir değerdir. Örnek çipe yazmaz. Gerçek ölçümle ayar uyguladıktan sonra sapmayı yeniden ölç.

**Deneysel 0.1.0.** Yazmaçlar yazılımla taklit edildi. Fiziksel PCF8523 testi henüz yapılmadı.

## Kurulum ve kullanım

1. Arduino IDE'de ESP32 kart paketinin 3.x sürümünü kullan. [ZIP dosyasını](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/archive/refs/tags/v0.1.0.zip) indir ve Taslak → Kütüphane Ekle → .ZIP Kütüphanesi Ekle adımlarını izle.
2. PCF8523 modelini kart üzerindeki işaretten doğrula. Tek başına 0x68 adresi yeterli değildir. SDA, SCL, ortak GND, güç ve sinyal seviyelerini modülün belgesine göre kontrol et. ESP32 sinyal uçlarına doğrudan 5 V bağlama.
3. QuickStart örneğini aç. Seri monitörde 115200 baud seç. Dönüş değerlerini kontrol et.

NTP ile saat eşitleme için aynı modülde [Universal RTC NTP Sync](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync) kullanabilirsin. Bu kütüphane bağımsız çalışır.
