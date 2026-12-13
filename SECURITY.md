# Security policy · Güvenlik ilkeleri

## Reporting privately

Use the [private advisory form](https://github.com/WorksDevLabs/flipper-xray/security/advisories/new) if available. If it is unavailable, open a public issue asking for a private contact channel with **no vulnerability details**. Include the affected release, firmware API and minimal reproduction steps in the private report. Remove device names, serial numbers, private scans and credentials. Fixes target the latest stable 2.x release. Old tags remain available for rollback.

## Trust boundaries

- X-Ray stores numbered maps, Ultra samples, settings and signatures on the SD card. Back up the entire X-Ray data directory privately before updates. Never commit SD contents or USB captures.
- Download from the tagged release. Verify the SHA-256 before installing. Hashes detect corruption. They are distributed from the same account as the application and are not an independent signature.
- Use a trusted computer and an unmodified local viewer. Live.html requests permission for the Flipper serial port and reads its **screen stream** during the session. A serial grant can confer broader device access than this viewer uses. The viewer sends a carriage return, starts RPC, starts and stops the screen stream, then closes the port. It sends no key events or storage commands. Stop before switching apps. Revoke the serial grant in browser site settings after use.
- Only decoded measurement values are kept in the bounded history. CSV export is explicit. The HTML files work offline, have restrictive content security policies and use no remote scripts or analytics. CSV input is bounded and rendered as text.
- Keep main protected against deletion and force pushes. Use a pull request and passing checks for changes. Review workflow permissions, dependencies, device writes and release checksums before merging. Pin actions to full commit hashes. Keep credentials out of checkout and pull requests.
- CI compiles measurement logic, checks the viewers and verifies release contents. A pattern scan checks common credential formats. It cannot establish the absence of every secret. If a secret appears, revoke it immediately and coordinate cleanup privately.
- A separate release job receives a short-lived repository write token only for uploading verified assets to a specific published tag. It never replaces an existing asset. Keep production secrets out of this job.

## Türkçe

Güvenlik açığını üstteki özel bildirim bağlantısından ilet. Bağlantı kapalıysa herkese açık bir konuda yalnızca özel iletişim kanalı iste. Sürümü, API numarasını ve yeniden üretim adımlarını özel kanaldan gönder. Seri numarası, gerçek ölçüm, ekran kaydı veya anahtar paylaşma.

Uygulamayı yüklemeden önce SHA-256 değerini kontrol et. SD karttaki **apps_data/xray2** dizinini özel olarak yedekle. USB izni verdiğin sayfa cihazla iletişim kurabilir. Sadece güvendiğin bilgisayarda sürümle gelen Live.html dosyasını aç. Oturumda Flipper ekran akışı okunur. Başka uygulamaya geçmeden önce Durdur’a bas ve tarayıcıdaki seri bağlantı iznini kaldır. CSV dışa aktarımı sana aittir.

Ana dal değişikliklerini inceleme isteği ve başarılı kontroller üzerinden geçir. Zorla gönderim ve dal silme kapalı kalsın. İş akışlarının izinlerini dar tut ve bağımlılık güncellemelerini incele. Sızan bir anahtarı hemen iptal et. Örüntü taraması tek başına güvenlik garantisi vermez.
