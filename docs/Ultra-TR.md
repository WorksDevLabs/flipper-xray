# X-Ray 2.2.0 • Ultra 100

Flipper Zero F7 · Momentum API 87.1 · Türkçe ve İngilizce

## Bir dakikalık deney

1. **Ultra 100** menüsünü aç. Sol ve sağ tuşuyla x16 seç. Telefon ve anahtarları uzaklaştır. Flipper'ın yönünü, USB kablosunu ve pedin yüksekliğini sabit tut. Mümkünse parayı kaydırabileceğin bir boşluk bırak.
2. **1/3 BOS** yazarken parayı çıkar. OK'ye bir kez bas. Cihaz önce 50 hazırlık okuması, ardından 100 kayıt alır. Bir aşama yaklaşık altı saniye sürer. Ekran değişene kadar bekle.
3. **2/3 HEDEF** yazarken 1 TL'yi daha önce işaretlediğin noktanın altına kaydır. Elini çek ve OK'ye bas. Bu aşamanın sonunda görünen değer ön sonuçtur.
4. **3/3 BOS** yazınca 1 TL'yi tamamen uzaklaştır. Pedin kalınlığı aynı kalsın. OK'ye bas. Cihaz iki boş ölçümle hedefi karşılaştırır ve sonuçla birlikte 300 satırlık CSV dosyasını kaydeder.
5. Sol ve sağ tuşları ayrıntıları açar. OK yeni deney başlatır. SD hatası görülürse OK aynı veriyi tekrar kaydetmeyi dener. Ölçüm sürerken Geri o adımı durdurur. Bitmemiş bir deneyden çıkışta OK kaydedilmemiş okumaları siler.

Parayı son aşamada yerinde bırakırsan kontrol geçerli olmaz. Cihaz fiziksel olarak paranın nerede olduğunu bilemez. Testten önce üç aşamayı da boş bırakarak ortamı kontrol edebilirsin.

## Ekranı yorumla

| Durum | Anlamı |
| --- | --- |
| Sinyal yok | Değişim, ortamdan ölçülen iz eşiğinin altında kaldı. Bu bir yokluk garantisi vermez. |
| İz / eşik altı | En az 8 grup aynı yönde değişti. Puan eşiği aşılmadı veya o seviyede yeterli destek yok. Ekrandaki çizgi ve dolu kutular birlikte okunur. Ses çıkmaz. |
| Zayıf sinyal | Her iki boş ölçüme göre puan eşiği aşıldı. Puan 1–7 aralığında. |
| Sinyal var | Puan 8–100 aralığında. |
| Kararsız | Saçılma yüksek veya gruplar yeterince uyuşmuyor. Cihazı sabitle ve yeniden dene. |
| Boş uyuşmadı | İlk ve son kontrol ayrıştı. Hedefi uzaklaştırdığını ve yüksekliğin sabit kaldığını kontrol et. |
| Ölçüm hatası | Ölçüm aralığının sınırında bir okuma var. Boş zeminde yeniden dene. |

10 kutu, onar okumalık grupların desteğini gösterir. Karar için rengin yanında durum yazısını da oku. Geçersiz ve eşik altı sonuçlarda sayısal puan yerine çizgi görünür. Dört farklı uyarı perdesi zayıf, düşük, orta ve yüksek puanları ayırır. Ses için Uyarı menüsünde Ses veya Hepsi seçili olmalı. Cihazın sessiz moduna uyulur.

**Derin ölçüm** 25 okumayla çalışmaya devam eder. İki ardışık değerlendirmede zayıf puan sürerse düşük perdeli, seyrek bir bildirim verir. Ultra 100 ise tek noktada karşılaştırma içindir. Ekran aydınlatması uygulama açıkken açık kalır.

## Bilgisayarda inceleme

Kayıtlar /ext/apps_data/xray2/ultra001.csv ile başlar. Ekrandaki CSV numarasına uygun dosyayı USB üzerinden bilgisayara kopyala. Ultra100.html dosyasını yerel tarayıcıda aç ve CSV'yi seç. Genlik ile faz arasında geçiş yap. Grafiğe dokunarak dört ayrı ADC okumasını inceleyebilirsin. Ağ bağlantısı gerekmez.

CSV'de A ilk boş, B hedef, C son boş ölçümdür. Her satır bir alan darbesine karşılık gelir. ms ilk aşamadan bu yana geçen milisaniyedir. a1–a4 genlik, p1–p4 faz değeridir. gain seçilen sayısal kazançtır. step32, floor32, gate32 ve drift32 sırasıyla fark, iz eşiği, puan eşiği ve boş ölçümler arasındaki kaymadır. Bunlar 1/32 ADC kodu birimindedir. Puan ve eşikler son kararın özetidir ve her satırda tekrarlanır. 0 puanı yorumlarken state alanına bak. Eski harita CSV'lerini XRay.html ile açmaya devam edebilirsin.

## Ölçüm sınırları

Kazanç, ölçülen farkın ekrana hangi ölçekte yansıtılacağını değiştirir. Anten gücünü değiştirmez. Gösterilen puan uzaklık veya yüzde olasılık anlamına gelmez. Aynı düzende mümkünse bir boş kontrol, bir hedef testi ve yeniden bir boş kontrol yap. Tek bir iz üzerinden nesne türü, derinliği veya güvenli delme noktası belirlenemez.

## Sürüm dosyaları

Uygulama Flipper Zero F7 ve Momentum API 87.1 için derlendi. Uygulama kapalıyken /ext/apps/Tools/xray2.fap yoluna kopyalanabilir. 2.1 ayarları ve örnek profiller aynı biçimde okunur. SHA256SUMS.txt dosyaları doğrulamak içindir. Kaynak yaması, projenin v2.0.0 etiketine uygulanır. Yama önceki ekran ışığı ve çift frekans iyileştirmelerini de içerir. Kişisel ölçümler ve profiller kurulum paketinde bulunmaz.
