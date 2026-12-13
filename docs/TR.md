# X-Ray 2 • Kullanım kılavuzu

[İndir](https://github.com/WorksDevLabs/flipper-xray/releases/latest) · [English](../README.md)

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
