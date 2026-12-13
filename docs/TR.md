# X-Ray 2 • Kullanım kılavuzu

[İndir](https://github.com/WorksDevLabs/flipper-xray/releases/latest) · [English](../README.md)

## 2.3.0 kararlı sürüm

[Uygulama](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/xray2.fap) · [Tam paket](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/XRay-2.3.0.zip) · [Güvenlik](../SECURITY.md) · [Ultra 100](Ultra-TR.md)

Yükseltmeden önce mevcut uygulamayı ve **/ext/apps_data/xray2/** klasörünün tamamını yedekle. İndirdiğin dosyayı PowerShell’de `Get-FileHash .\xray2.fap -Algorithm SHA256` ile kontrol et. Sonucu sürümün SHA256SUMS.txt kaydıyla karşılaştır. Önceki sürüme dönmek için uygulamayı kapatıp yedeklediğin FAP’ı aynı konuma kopyala.

### İmza

1. Ana menüde **Imza** satırında sağ ve solla S1–S4 arasından seç. Yıldız dolu yuvayı gösterir. Mevcut P1–P4 profilleri ayrı kalır.
2. Metali uzaklaştır. OK ile referansı al. Aynı nesneyi merkezde 5 mm aralıkla tut. Kararlı sinyal geldiğinde OK’ye bas.
3. Aralığı 10 mm’ye çıkar. Merkez ve açıyı koru. İkinci ölçüm kararlı ve yeterince düşük olunca tekrar OK’ye bas. Gösterilen iki değer ham genlik ve faz farklarının toplamıdır. Her biri çeyrek ADC birimindedir.
4. OK kaydeder. Geri iptal eder. Karşılaştırma için **Tara** seçip aynı sırayı uygula. Benzer kayıt yoksa veya adaylar birbirine çok yakınsa **Belirsiz** görünür. Cihaz mesafeyi kendisi ölçmez. Sonuç metal cinsini belirlemez.

### USB grafik

qFlipper’ı kapat. **USB grafik** seçip boş zeminde kalibrasyonu tamamla. Bilgisayarda paketteki **viewer/Live.html** dosyasını Web Serial destekleyen Chrome veya Edge ile aç. **USB bağla** düğmesiyle Flipper’ı seç. Son 240 ölçüm görünür. CSV indir ile son 3.600 ölçümü saklayabilirsin. Süre bilgisayara varış zamanıdır. Başka uygulamaya geçmeden önce **Durdur** düğmesini kullan. Beş dakika tuşa basılmazsa Flipper ölçümü bitirir. Yeniden bağlanmadan önce CSV’yi kaydet.

### Isı haritası ve hassasiyet

Haritada tüm noktalar tamamlanınca yukarı tuşu hücre ve **Tahmin** görünümünü değiştirir. Noktalar ölçümdür. Aralarındaki tonlar tahmindir. Sol ve sağ ile gerçek kayıtları incele. Bilgisayarda **viewer/XRay.html** üzerinden tamamlanmış CSV’yi açıp **Isı haritası** seç. Yarım kalan haritalarda hücre görünümünü kullan.

**Oto** ayarında Canlı, Tepe bul ve USB grafik üç kez art arda 94 veya üzeri onaylı puanda kazancı düşürür. 12 kez art arda 32 veya altında kalınca kalibrasyon sınırına kadar birer kademe artırır. Ölçek değişince MAX sıfırlanır. Karşılaştırmalı deneyler için elle x16 seç. Harita boyunca kazanç sabittir.

**Ultra 100** için sıralama boş zemin, hedef, tekrar boş zemindir. Son aşamada parayı mutlaka kaldır. Kayıtları **viewer/Ultra100.html** ile incele.

## İlk tarama

SD kartta **/ext/apps/Tools/xray2.fap** dosyası varsa X-Ray 2'yi doğrudan aç. İlk kurulumda sürüm sayfasından xray2.fap dosyasını indir. Uygulama kapalıyken qFlipper ile Tools dizinine kopyala. Sürüm Momentum API 87.1 ve F7 için derlendi. Önceki X-Ray uygulaması ve kayıtları ayrı tutulur.

1. **Tepe bul** ekranında sol ve sağ ile kazancı seç. **x16** sabit kazançtır. **A16**, cihazın otomatik olarak x16 seçtiğini gösterir.
2. Telefon, kart ve metal eşyalardan uzaklaş. Hedefin bulunmadığı bir noktada, tarayacağın yüzeye paralel dur. OK'ye bas ve yaklaşık iki saniye bekle.
3. Örnek olarak bir madeni parayı ince bir ped altına yerleştir. Flipper'ın arkasını aynı yönde tutarak yavaşça kaydır. Hedefin üstünde bir saniye bekle, sonra boş alana geri dön. Aynı yolu ters yönde de dene.
4. Büyük sayı süzülmüş puandır. 4/5, son beş okumanın dördünün eşiği geçtiğini gösterir. MAX tek bir sıçramayla yükselmez. 1–27 zayıf, 28–63 orta, 64–100 güçlü tepkidir. OK tepeyi temizler. Yukarı grafik ve tepe arasında geçiş yapar. Aşağı yeni referans almayı sağlar.

![Ana ekran](menu.png)

## Hangi modu seçmeliyim?

**Derin ölçüm** zayıf bir değişimin sabit noktada sürüp sürmediğini araştırır. 25 okumayı bekle. OK sonucu dondurur veya yeni seri başlatır. Değişken işareti çıkarsa eli ve mesafeyi sabitle. Bu modda daha uzun ölçüm yapılır. Fiziksel derinlik ölçülmez.

**Çift frekans** NFC alan farkını ve 125 kHz anteninin darbe süresi değişimini sırayla ölçer. Üst değer 0–100, alt değer mikrosaniyedir. REF başlangıçtaki LF darbe süresini, Fark referans okumalarının aralığını gösterir. Alt satırdaki küçük oynamaları bu aralıkla karşılaştır. Çizgi görünürse geçerli LF örneği yoktur. İki sonuç birbirine eklenmez.

**Profil** dört ayrı nesne örneğini kaydeder. Önce P1–P4 yuvalarından birini seç. OK ile boş alanda referans al. Ardından hedefi yerleştir. Değer sabitlenince OK'ye bas. Nesneyi aynı mesafeye yeniden yerleştirerek toplam üç kayıt al. Her seferinde en az bir saniye bekle. Dolu yuva yıldızlıdır. Yuvaları not et. Örneğin P1 bir madeni parayı, P2 farklı bir nesneyi temsil edebilir. Eşleştirme otomatik yapılır. Mesafe veya açı değişince eşleşme de değişebilir. Belirsiz profillerde sistem sonuç vermeyebilir.

**Harita** için menüde sol veya sağ ile boyut seç. Eşit aralıklı noktaları önceden işaretle. A1 sol üsttedir. İlk satırda sağa, ikinci satırda sola ilerle. Flipper'ı döndürme. Her noktada OK'ye bas. Sol tuş son kaydı geri alır. Küçük nokta henüz ölçülmemiş hücreyi, çizgi sıfırı ve koyu desen daha yüksek puanı gösterir.

**Oto tara** aynı sırayı zamanlayıcıyla izler. Referans ekranında Yukarı ve Aşağı ile 1, 2, 3 veya 5 saniye seç. İlk denemede 2 ya da 3 saniye kullan. A1'de sabit dur, mavi ışıkla sonraki konuma geç. OK duraklatır veya sürdürür. Sol tuş son hücreyi geri alır ve taramayı duraklatır. Cihaz hareketini kendin kontrol et. Tarama konumları sıraya göre atanır.

**Uyarı** satırında sol ve sağ ile Kapalı, LED, Ses, Titreşim veya Hepsi seç. OK kısa deneme yapar. Cihazın sessiz moduna uyulur. Bildirimler 8 puanda başlar ve 4 altına inince yeniden kurulur. **Dil** satırında OK ile Türkçe ve İngilizce arasında geçiş yapabilirsin. Ayarları saklamak için ana menüden Geri ile çık.

## Kayıtları bilgisayarda inceleme

Haritalar **/ext/apps_data/xray2/map001.csv** ile başlayan dosyalara yazılır. Kayıt hatasında kartı kontrol edip OK ile tekrar dene. Bitmeyen bir tarama beş dakika hareketsiz kaldığında mevcut noktalar kaydedilmeye çalışılır. Tamamlanmış haritayı sol ve sağ tuşlarıyla incele.

USB üzerinden CSV'yi bilgisayara kopyala. **XRay.html** dosyasını yerel tarayıcıda aç. CSV aç düğmesiyle kaydı seç. Beyaz çerçeve en yüksek pozitif puanları gösterir. Bir hücreye tıklayarak genlik, faz, referans ve kazancı gör. Dosya bilgisayarında kalır. Ayar ve profil yedeği için xray2 klasöründeki a.bin ve b.bin dosyalarını birlikte sakla.

Bu uygulama deneysel bir alan ölçer. Hedefin türünü, derinliğini veya iç yapısını belirlemez. Duvar delme gibi güvenlik gerektiren işlemlerde kullanma.
