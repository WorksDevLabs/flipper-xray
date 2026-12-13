# X-Ray 2.1.0 • Hızlı kullanım

Flipper Zero F7 · Momentum API 87.1 · Uygulama yolu /ext/apps/Tools/xray2.fap

## Aynı hedefi iki şekilde ölç

1. Derin ölçüm ekranında x16 seç. Parayı uzaklaştır. Flipper'ın arka yüzü aşağıdayken boş ped üzerinde OK'ye bas ve referans tamamlanana kadar sabit tut.
2. Hedefi yerleştir. 25/25 göründükten sonra cihazı her hareket ettirdiğinde en az iki saniye daha bekle. OK son okumayı tutar. Yeniden OK yeni seriyi başlatır. MAX bu oturumdaki en güçlü desteklenmiş sonuçtur. Büyük sayı o anki puandır.
3. Yukarı tuşuyla aynı referansı koruyarak Çift frekans ekranına geç. İki kanal sırayla ölçülür. LF için beş geçerli ölçüm bekle. Yukarı tuşuyla geri dönebilirsin. Mod değiştirince eski örnekler ve MAX temizlenir. Yeniden referans almak için aşağı tuşunu kullan.
4. Hedefi çıkar. Boş ölçümün geri gelip gelmediğini kontrol et. Pedin kalınlığı, kablonun yönü, cihazın yönü veya masa değiştiyse boş zeminde tekrar kalibre et. Cihaz hedefin üzerindeyken referans alırsan bu durumu başlangıç kabul eder.

## Derin ölçümün gösterdikleri

Ekran 25 okumayı beş gruba ayırır. Her beşli grubun genlik ve faz medyanları alınır. Bu beş sonuçtan tekrar medyan hesaplanır. Başlangıçtaki 25/25 sayacı dolunca çubuklar, aynı yönde destek veren grupları gösterir.

| Gösterge | Yorum |
| --- | --- |
| Sinyal yok | Belirgin bir değişim ölçülmedi. Bu, ortamın kesinlikle boş olduğunu göstermez. |
| İz / eşik altı | En az dört grupta tekrarlanan küçük bir fark var. Normal puan eşiği aşılmıyor. Çubuklar iz desteğini gösterir. Alarm ve MAX güncellemesi yok. Hedefi çıkarıp geri koyarak tekrarla. |
| Zayıf | En az dört grupta eşik aşılmış ama puan 8'den düşük. İlk alarmı tetiklemez. |
| Sinyal var | En az dört grupta tutarlı bir değişim ve 8 veya üzeri puan var. Uyarı tercihin geçerlidir. |
| Değişken | Okumalar değişiyor veya gruplar yeterince uyuşmuyor. MAX ve alarm için kullanılmaz. Cihazı sabit tut. |

## Çift frekansı yorumla

**NFC**, 13,56 MHz alanındaki genlik ve faz değişiminin 0–100 puanıdır. **LF**, 125 kHz kanalındaki darbe süresinin başlangıca göre farkıdır. Eksi işareti kısalan, artı işareti uzayan süreyi anlatır. Alt satır LF referansını ve o ölçüme özel karar eşiğini mikrosaniye cinsinden gösterir.

“İki kanal” her iki ölçümde de tutarlı değişiklik görüldüğünü belirtir. “Yalnız NFC” veya “Yalnız LF” tek kanaldan destek alındığı anlamına gelir. LF için son beş ölçümden en az dördünün aynı yönde eşiğe ulaşması ve son ölçümün de bu yönde olması gerekir. Okuma kaybolduğunda eski onay kaldırılır. LF verisi gelmezse yeniden ölçüm yap. Uyarılar NFC puanına bağlıdır.

Bu ölçüm ek bir kontrol sağlar. Madeni para ile anahtarı LF değerine bakarak ayıramazsın. Nesne örneklerini karşılaştırmak için aynı açı ve mesafede Profil ekranını kullan. Hiçbir mod metal türünü, gerçek derinliği veya güvenli delme noktasını belirlemez.

## Paket

Bu dosyalar 2.1.0 yerel sürümüne aittir. xray2.fap kurulabilir uygulamadır. SHA256SUMS.txt dosya bütünlüğünü kontrol etmek içindir. Kaynak değişiklikleri v2.0.0 tabanından itibaren tek yamada bulunur. Önceki arka ışık düzeltmesi dahildir. Test amaçlı referans değerleri veya kişisel profil kayıtları uygulamaya eklenmemiştir.
