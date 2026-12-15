# Changelog

## 1.1.5 – 2026-12-15

- Right-click menu in the extension list: during a call "Connect call to … now" (blind transfer without the transfer dialog) and "Transfer to …"; when idle "Call …" and, for a busy extension, "Take over call from …"
- Take over calls (Settings > Account > Take over calls): KSipPhone dials a server code followed by the extension (e.g. **8300) and the server connects that extension's call to you; offered for the configured extensions (several possible, empty: all) while they are busy. The server must offer it (Asterisk: a dialplan extension using Bridge())
- Picking a search result only fills in its number; calling needs a click on Call (or Enter). Since 1.0.1 a pick called right away, so a wrong pick in the drop-down called somebody
- The phonebook error disappears once the directory is reachable again (e.g. after starting without network): retries after 10 s, 30 s, 1 and 2 minutes, then every 5 minutes, and right away when SIP registers; the extension list is filled then, too
- Ringback, busy and error tones are no longer deleted at startup when KSipPhone is installed into the home directory (e.g. ~/.local), where its sound files and its baresip directory are the same

## 1.1.4 – 2026-12-03

- Recovers by itself when the SIP connection cannot be set up, e.g. when KSipPhone starts at login before the network has all its addresses: it restarts the SIP engine (after 10 s, 30 s, 1 and 2 minutes, then every 5 minutes) instead of staying unregistered until the next restart; the status line shows the error and when the next attempt follows

## 1.1.3 – 2026-11-30

- The codec badge shows the codec actually in use (the one baresip encodes with); before it took the first codec name anywhere in the call statistics and could show a wrong one, e.g. "Opus" during an EVS call

## 1.1.2 – 2026-11-30

- The codec badge shows the codec: a green "HD G.722", "HD Opus", "HD AMR-WB", "HD EVS" for wideband calls, the name (e.g. "G.711") otherwise
- AMR and AMR-WB in the packages with bundled baresip (.deb, AppImage, Windows, macOS) and the Flatpak build
- Re-registers by itself after network changes, e.g. when KSipPhone starts at login before the network is up (failed for good before)
- A leftover baresip of the previous instance no longer survives a restart
- For your own builds only: optional EVS codec (`-DKSIPPHONE_BUNDLE_EVS=ON` with the 3GPP reference code you download yourself; not in any released package), super-wideband by default

## 1.1.1 – 2026-11-26

- "Back" during a consultation (attended transfer) hangs up the consultation and returns to the waiting caller (did nothing before)
- One click is enough on Call (and other buttons) while the search drop-down is open (the first click used to only close it)

## 1.1.0 – 2026-11-26

- Translations: French, Spanish, Italian, Dutch, Polish, Portuguese (Brazil), Czech, Swedish, Russian, Japanese, Chinese (Simplified), Hindi, Arabic, Persian, Urdu (machine-assisted; corrections welcome); menu entry, notifications and store summary translated too
- Right-to-left layout for Arabic, Persian and Urdu (the keypad keeps 1 2 3 from left to right)
- The call button is only enabled when a call is possible: registered and a number entered (accepting an incoming call always works)
- All keypad keys have the same width (they no longer depend on the button texts below)

## 1.0.2 – 2026-11-26

- Enter in the number field calls the typed number, even while search results are shown (a selected result is still called as before)

## 1.0.1 – 2026-11-26

- Picking a search result calls right away (during a call: transfer), like a click in the extension list
- The window keeps its height when a call starts (room for the call info is reserved)
- Caller photo in the right size on scaled displays (was shown 1.5x / 2x)
- The search field is cleared after a call

## 1.0.0 – 2026-11-26

Feature-complete for a simple SIP phone.

- Call waiting: a second call during a call can be accepted (the first is held), declined or swapped with
- Do not disturb: in the tray menu and the window; calls are shown silently or rejected (busy);
  follows the desktop's do-not-disturb
- Call history: missed, incoming and outgoing calls with filter, call back, copy number, delete
- Extensions for the presence list automatically from the LDAP phonebook (internal numbers; numbers the
  server offers no status for are left out), plus additional ones
- Media (Linux): music and videos are paused during calls; media keys and headset buttons answer and hang up
- Mute follows the system microphone mute (Linux); push to talk (KDE)
- Window always on top (also on KDE Plasma Wayland), window position remembered on Plasma Wayland
- Keyboard shortcuts in the window and global shortcuts (KDE): accept, hang up, mute, push to talk,
  show dialer, do not disturb, call the number in the clipboard
- New settings tab "Controls"

## 0.2.4 – 2026-11-26

- Call transfer: blind, or attended (consult the target first, then connect or go back)
- Presence: list of internal extensions next to the keypad (free / busy / offline), with its own filter,
  sorting (number, first name, last name, status) and "only online" / "only free"; click to call,
  during a call click to transfer. Needs presence on the server (Asterisk: hints and modules, see README)
- Keep-alive for firewalls/NAT (on by default): re-registers every 90 s so incoming calls and status
  updates are not dropped by stateful firewalls
- Search: results from the first letter, sorted alphabetically, name format "First Last" or "Last, First",
  icons for source (LDAP / address book) and number type (mobile / home / work), drop-down closes when
  the field is cleared
- Codec list: clear gap between check box and name in every style (Windows 11 overlapped)
- Window: two columns (keypad, extension list), list can be hidden, size and layout are remembered;
  smaller search font

## 0.2.3 – 2026-11-26

- Settings in tabs: Account, Audio, Phonebook
- Address book of the computer as a second contact source after LDAP (names, photos, search):
  KDE (KPeople, incl. phone contacts via KDE Connect), GNOME / Evolution (only when Evolution Data
  Server is running; no package dependency), macOS Contacts (asks for permission once)
- Windows / macOS: light icons in dark mode, follows switching between light and dark

## 0.2.2 – 2026-11-26

- Settings: codecs as a list with checkboxes; drag & drop or the arrow buttons set the preference
- More codecs: L16 (16 kHz, for the local network) in all packages; AMR-WB and AMR when the installed baresip
  provides them. Codecs the engine cannot use are shown greyed out
- Windows / macOS: all icons come from the bundled Breeze set (the settings icon was missing on Windows)

## 0.2.1 – 2026-11-26

- Windows: the engine (`baresip.exe`) did not start because `libre.dll` was missing from the installer and the
  portable ZIP. libre is now linked statically, and the build checks that every DLL is part of the package.
- Packaging: the `.deb` is uploaded to the release automatically.

## 0.2.0 – 2026-11-26

Packages for all platforms and a more portable engine.

**Downloads**
- Windows: installer (per user, registers `tel:`/`sip:`/`callto:` links, optional autostart) and portable ZIP
- macOS (Apple Silicon): `.dmg` – unsigned, open it the first time with right-click → Open
- Linux: `.deb` (Debian testing, Ubuntu ≥ 25.04; ships its own baresip 4.6), `.rpm` (Fedora; uses the distribution's baresip),
  AppImage (runs on distributions from about 2022 on), Flatpak bundle
- Arch: `PKGBUILD`s for the AUR in `packaging/aur`

**Changes**
- Engine control via baresip's `ctrl_tcp` (loopback TCP) instead of D-Bus; no fixed bus name any more
- Passwords in the system keychain via QtKeychain (KWallet / Secret Service, Windows Credential Manager,
  macOS Keychain); passwords stored by 0.1 are taken over from KWallet
- Audio devices listed through Qt Multimedia instead of `pw-dump`
- Single instance via a local socket instead of D-Bus; new `--settings` option
- baresip is stopped automatically if KSipPhone dies (Linux)
- baresip's module directory is found automatically on Arch, Debian/Ubuntu and Fedora
- Builds without KDE Frameworks (Windows, macOS): Qt tray icon, incoming calls bring the dialer to the front
- Application icon; status line shows the account without port

## 0.1.0 – 2026-11-25

First public release: an audio-only SIP softphone for KDE Plasma on top of baresip.

- Tray application (StatusNotifierItem), dialer window, `--minimized` for autostart
- Incoming calls as KDE notifications with accept / decline, caller name and photo
- Missed calls time out into Plasma's notification history with *Call back*
- Voicemail: message-waiting indicator in window and tray, notification, call the mailbox
- Read-only LDAP phonebook: search while typing, name and `jpegPhoto` lookup
- HD / codec indicator, call timer, keypad with DTMF (RFC 4733, SIP INFO, auto), mute, hold
- Microphone, speaker and separate ring device (PipeWire), any ring tone, once or continuous
- Optional WebRTC echo cancellation, optional IPv6 preference
- Password in KWallet; handler for `tel:`, `sip:`, `sips:` and `callto:` links
- German translation
