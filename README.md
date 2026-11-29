# WinMTR Custom (v1.1.0)

Thank you for using **WinMTR v1.1.0** — modernized & maintained by **kutuk0**!
**WinMTR v1.1.0** — **kutuk0** tarafından modernize edilmiş ve geliştirilmiştir.

---

## English

### About
WinMTR is a free Windows network diagnostic tool combining `traceroute` and `ping` into a single real-time view, featuring an async `IcmpSendEcho2` engine, DNS caching, accurate 64-bit packet-loss/RTT stats, Dark Mode, and full **English / Turkish** language support.

### What's New in v1.1.0
- **Turkish Language Support**: Full Turkish (`tr`) and English (`en`) localization across all dialogs, list columns, status bar, reports, and ICMP error messages.
  - Auto-detects Windows UI language on first launch and saves your preference in the Registry.
  - Live language switching from **Options → Language** without restarting.
  - CLI language flag: `--lang tr` / `-g tr` or `--lang en` / `-g en`.
  - Embedded UTF-8 `activeCodePage` manifest + Unicode clipboard (`CF_UNICODETEXT`) & UTF-8 TXT/HTML export for crisp Turkish characters on every Windows locale.
- **Host History Dropdown Optimization**:
  - Fixed runaway downward auto-scrolling when hovering or scrolling near the bottom of the host history dropdown.
  - Added smooth, bounded mouse-wheel & high-precision touchpad scrolling that stops cleanly at list edges.
  - Expanded visible dropdown height to 14 rows with automatic width adjustment for long hostnames.
  - Protected **Clear History** so it only triggers on explicit selection (`Click` / `Enter`), preventing accidental clears on `Esc` or outside clicks.
- **Auto-Sizing & Window Layout Improvements**:
  - Clean centered initial window dimensions and dynamic hop/hostname column auto-sizing.
- **Repository Hygiene**:
  - Removed prebuilt `WinMTR.exe` from the `main` branch; download ready-to-run executables from the **Releases** page.

### Installation & Usage
1. Download `WinMTR.exe` from the [GitHub Releases](https://github.com/kutuk0/winmtr-custom/releases) page (no installation required).
2. Enter a hostname or IP address (e.g. `github.com` or `1.1.1.1`) and click **Start**.
3. Open **Options** to adjust ping interval, packet size, history limit, **Dark Mode**, and **Language**.
4. Copy or export results as **Text** or **HTML**.

#### Command Line
```cmd
WinMTR --help              # Show available options
WinMTR --lang tr           # Launch in Turkish
WinMTR --dark github.com   # Trace a host in Dark Mode
```

---

## Türkçe

### Hakkında
WinMTR, `traceroute` ve `ping` araçlarını tek bir gerçek zamanlı arayüzde birleştiren ücretsiz bir Windows ağ tanılama aracıdır. Asenkron `IcmpSendEcho2` motoru, DNS önbellekleme, hassas 64-bit paket kaybı/gecikme istatistikleri, Karanlık Mod ve tam **Türkçe / İngilizce** dil desteği sunar.

### v1.1.0 Yenilikleri ve Düzeltmeler
- **Türkçe Dil Desteği**: Tüm pencereler, tablo sütunları, durum çubuğu, dışa aktarma raporları ve ICMP hata mesajları için tam Türkçe (`tr`) ve İngilizce (`en`) desteği eklendi.
  - İlk açılışta Windows arayüz dilini otomatik algılar ve tercihinizi kayıt defterinde saklar.
  - **Seçenekler → Dil** üzerinden uygulamayı yeniden başlatmadan anlık dil değiştirme.
  - Komut satırı desteği: `--lang tr` / `-g tr` veya `--lang en` / `-g en`.
  - Gömülü UTF-8 `activeCodePage` manifesti, Unicode pano kopyalama ve UTF-8 TXT/HTML dışa aktarma ile tüm Windows sistem dillerinde sorunsuz Türkçe karakter gösterimi.
- **Hedef Geçmişi Açılır Liste Optimizasyonu**:
  - Hedef listesindeki IP/alan adlarını kaydırırken listenin takılı kalıp kendi kendine aşağı inmeye devam etme hatası giderildi.
  - Fare tekerleği ve hassas touchpad için kenarlarda düzgün duran, akıcı kaydırma desteği eklendi.
  - Açılır liste yüksekliği 14 satıra çıkarıldı ve uzun alan adları için genişlik otomatik ayarlanır hale getirildi.
  - **Geçmişi Temizle** seçeneği yalnızca açıkça seçildiğinde (tıklama / `Enter`) çalışacak şekilde güvenli hale getirildi.
- **Pencere ve Sütun Otomatik Boyutlandırma**:
  - Açılış pencere boyutu ve atlama/alan adı sütunlarının dinamik boyutlandırması iyileştirildi.
- **Depo Düzeni**:
  - `WinMTR.exe` dosyası `main` dalından çıkarıldı; hazır çalıştırılabilir sürümler **Releases** bölümünde paylaşılacaktır.

### Kurulum ve Kullanım
1. [GitHub Releases](https://github.com/kutuk0/winmtr-custom/releases) sayfasından `WinMTR.exe` dosyasını indirin (kurulum gerektirmez).
2. Hedef alan adını veya IP adresini yazıp (örn. `github.com` veya `1.1.1.1`) **Başlat** düğmesine tıklayın.
3. **Seçenekler** penceresinden ping aralığı, paket boyutu, geçmiş limiti, **Karanlık Mod** ve **Dil** ayarlarını yapılandırın.
4. Sonuçları **Metin** veya **HTML** olarak kopyalayın ya da dışa aktarın.

#### Komut Satırı
```cmd
WinMTR --help              # Kullanılabilir seçenekleri gösterir
WinMTR --lang tr           # Türkçe arayüz ile başlatır
WinMTR --dark github.com   # Hedefi Karanlık Modda izler
```

---

## Changelog / Sürüm Geçmişi

| Date | Version | Changes (EN) | Değişiklikler (TR) |
|------|---------|--------------|--------------------|
| 2026-11-29 | **v1.1.0** | Added Turkish localization (`--lang`, live switcher, UTF-8 manifest), fixed host dropdown runaway scroll & smooth wheel scrolling, auto window/column sizing, moved `WinMTR.exe` out of `main` to Releases. | Türkçe dil desteği (`--lang`, anlık dil değişimi, UTF-8 manifest), hedef açılır liste kaydırma takılma düzeltmesi ve akıcı tekerlek kaydırması, otomatik pencere/sütun boyutlandırma, `WinMTR.exe` Releases'a taşındı. |
| 2026-11-29 | **v1.0.0** | Modernized by kutuk0: Async `IcmpSendEcho2` engine, DNS caching, adaptive timeouts, 64-bit accurate loss/RTT stats, and full Dark Mode UI. | kutuk0 tarafından modernize edildi: Asenkron `IcmpSendEcho2` motoru, DNS önbelleği, uyarlanabilir zaman aşımı, 64-bit hassas istatistikler ve tam Karanlık Mod arayüzü. |
| 2011-01-31 | v0.92 | Fixed reporting errors for very slow connections. | Çok yavaş bağlantılar için raporlama hataları düzeltildi. |
| 2011-01-11 | v0.91 | Released under GPL v2. | GPL v2 lisansı ile yayınlandı. |
| 2010-12-24 | v0.9 | Support for 32-bit and 64-bit Windows. | 32-bit ve 64-bit Windows desteği eklendi. |

## License / Lisans
WinMTR is Open Source Software licensed under **GPL v2** ([GNU General Public License v2.0](http://www.gnu.org/licenses/gpl-2.0.html)).
