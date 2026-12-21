# SimulIDE za Amperix (odcep SimulIDE 1.1.0)

Ta repozitorij je **spremenjena različica SimulIDE 1.1.0** za učno platformo Amperix (doktorska
raziskava). Študenti program prenesejo z GitHuba (samo Windows). Ostali deli Amperixa so v
repozitoriju `Rokachello/amperix` in se jih v tem pogovoru ne dotikaj.

Z uporabnikom govori slovensko, neformalno, kratko. Sporočila pri commitih so slovenska.

## Cilj odcepa

1. Shranjena datoteka `.sim1` naj vsebuje **celotno vezje, vrednosti elementov in izvedene meritve**,
   da jo tutor v Amperixu lahko prebere. Vezje in vrednosti že shrani izvirni SimulIDE; meritve
   (voltmeter, LED, vozlišča, serijski izpis) so **še neimplementirane** (glej Odprto).
2. Poenostavitve za študente: Arduino brez nastavljanja poti, prevajanje brez težav z mapo,
   razumljiv izpis, drsniki pri senzorjih, standardni simboli.
3. Kasneje morda spremenjeni ali novi elementi.

## Pravila (obvezno)

- **Licenca GPLv3** (`COPYING`). Vsaka spremenjena datoteka ima v glavi opombo
  »Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), datum: kaj.«.
  Vsako spremembo opiši tudi v `AMPERIX-SPREMEMBE.md` (z datumom in imeni datotek). Izvirna koda je v
  prvem commitu (eeTools/SimulIDE-dev, 5b19d5e1); ne prepisuj zgodovine.
- **Datoteke morajo ostati združljive z izvirnim SimulIDE 1.1.** Nove podatke dodajamo tako, da jih
  izvirnik preskoči (npr. vrstice, ki se ne začnejo z `<item`). `REV_NO` je 2200: številke ne
  zmanjšuj, sicer SimulIDE ob odprtju datoteko obravnava kot staro in premakne žice.
- **Format meritev je dogovorjen z Amperixom** (bere ga `backend/app/modules/connectors/sim1.py`).
  Opis: `docs/simulide-format.md` v repozitoriju `Rokachello/amperix`, razdelek »Blok meritev
  (amperix-sim1-meas/1)«. Formata ne spreminjaj brez uporabnika; če ga je treba razširiti, to
  povej, da se posodobi tudi razčlenjevalnik.
- Glava shranjene datoteke ima atribut `amperix="1"` (`circuit.cpp`).
- Ključev, gesel ali podatkov študentov ne vnašaj v repozitorij.

## Gradnja

- **Windows, GitHub Actions:** `.github/workflows/windows.yml` (Qt 5.15.2, MinGW 8.1, windeployqt).
  Zažene se ob potisku na `main`, ročno (Actions → Windows → Run workflow) ali ob objavi izdaje
  (`release: published`). Rezultat je ZIP `SimulIDE-1.1.0-Amperix-Windows-64bit` med artefakti.
  Gradnja traja približno 5 minut: `gh run watch <id> -R Rokachello/amperix-simulide`, nato
  `gh run download <id> -R Rokachello/amperix-simulide -D /tmp/...`. ZIP pošlji uporabniku s
  `SendUserFile`.
- **Seja ne more** potiskati oznak ali ustvarjati izdaj prek REST/GraphQL. Izdajo objavi uporabnik
  ročno (Releases → Draft a new release → Publish), delovni tok nato priloži ZIP.
- **Hitro preverjanje sintakse v oblaku** (Windows se tam ne da zagnati):
  `apt-get install -y qtbase5-dev qttools5-dev-tools`, nato
  `uic` za vse `*.ui` v `/tmp/uigen`, nato
  `g++ -std=c++14 -fsyntax-only -fPIC -Wno-deprecated-declarations -I/tmp/uigen -I<qt dirs> $(find src -type d -printf '-I%p ') <datoteka>.cpp`.
  To odkrije manjkajoče `#include` in napake v tipih; **dejanskega delovanja ne preveri**.
  Uporabniku vedno povej, kaj je preizkušeno (prevod) in kaj ne (zagon v Windows).
- V `SimulIDE.pro` je na Windows `BUILD_DATE` iz `AMPERIX_BUILD_DATE`, koraka `PRE/POST_TARGETDEPS`
  pa sta samo za `!win32`.

## Pomembne datoteke

| Datoteka | Kaj |
|---|---|
| `src/gui/circuitwidget/circuit.cpp` | shranjevanje (`circuitToString`, glava z `amperix="1"`); sem pride blok meritev |
| `src/gui/editorwidget/debuggers/inodebugger.cpp/.h` | Arduino: samodejna pot do IDE, kopiranje skice v mapo s pravim imenom, slovenski izpis in namigi (`report`, `hintFor`) |
| `src/gui/circuitwidget/components/passive/reactive/elcapacitor.cpp` | elektrolitski kondenzator (EU simbol, +) |
| `src/gui/circuitwidget/components/passive/resist_sensors/ldr.cpp`, `thermistor.cpp` | drsnik, prikaz vrednosti, NTC |
| `src/gui/circuitwidget/components/sources/battery.cpp` | baterija z + in − |
| `src/gui/dialed.cpp`, `dialwidget.cpp` | vrtljivi gumb ali drsnik (lastnost »Slider«) |
| `resources/data/arduino/*` | definicije plošč (Uno, Nano, Mega, Duemilanove); vgrajena LED pina 13 je že v podvezjih |
| `src/gui/circuitwidget/amperixmeas.cpp` | blok meritev, posnetek ob ustavitvi (`Simulator::stopSim` → `Circuit::amperixSnapshot`) |
| `src/gui/circuitwidget/components/outputs/leds/led.cpp` | simbol LED po IEC 60617, sij sorazmeren svetlosti (`Led::paint`) |
| `resources/translations/simulide_sl.ts`, `amperix_sl_slovar.py` | slovenščina; po spremembi nizov v kodi: `lupdate` (ukaz v glavi skripte), nato skripta izpiše manjkajoče, dopolni `SL` |
| `resources/translations/qt/qt_sl.ts` | Qt gradniki v slovenščini (+ `QPlatformTheme` za gumbe Da/Ne) |
| `src/gui/circuitwidget/components/sources/battery.cpp` | tudi dvopolni »Napetostni vir (DC)« (`DcSource`, `libraryItemDc`) |
| `AMPERIX-SPREMEMBE.md` | seznam sprememb za GPL |

## Odprto (po prednosti)

1. **Meritve v `.sim1`: narejeno 2026-12-15** (`amperixmeas.cpp`, klic v `Circuit::saveCircuit`).
   Še preveriti na pravem laboratorijskem vezju (`osnovnoVezje.sim1`, uporabnik ga priskrbi) in na Windowsu.
   Serijski izpis se zapiše samo, če je bil serijski monitor plošče odprt.
   Po ustavitvi simulacije se zapiše posnetek zadnjega zagona z `lastrun="true"` (razširitev formata,
   2026-12-15). Amperixov `sim1.py` to upošteva od `sim1/n2` (PR Rokachello/amperix#1, 2026-12-21:
   `lastrun`, polariteta baterije, `DcSource`, referenca 0 V brez mase).
   Posnetek ob ustavitvi se med urejanjem vezja zavrže (`Circuit::amperixSnapshot`): simulacijo ustavi
   tudi `Connector::closeCon`, preden nastavi končni pin (sesutje 2026-12-21, popravljeno).
2. **»Prilepi kodo in zaženi«:** ukaz v kontekstnem meniju plošče Arduino (prilepi kodo, samodejna
   mapa skice, prevedi, naloži). Že obstoječe: gumb »Naloži« sam najprej prevede.
3. Tipka (Push) je narisana kot debela črta brez kontaktov; Fixed Voltage in Rail imata nestandardna
   simbola; potenciometer naj ima privzeto drsnik; opamp naj ima privzeto vklopljene napajalne
   priključke (skripta uči nasičenje in napajanje). Uporabnik je te popravke zaenkrat odložil.
4. Morebitni »L« ob vgrajeni LED na slikah plošč (zdaj je ugasnjena črna, zato jo je lahko spregledati).
5. Neobvezno: arduino-cli in jedro AVR v ZIP (približno 150 MB).

## Znano

- **Preizkus v oblaku zares deluje:** SimulIDE se da zgraditi na Linuxu (`apt-get install -y qtbase5-dev
  qttools5-dev-tools libqt5svg5-dev libqt5serialport5-dev qtmultimedia5-dev`, v `build_XX`: `qmake
  SimulIDE_Build.pro && make -j4`, ~15 min) in zagnati s `QT_QPA_PLATFORM=offscreen`. Za samodejni
  zagon simulacije in shranjevanje se v **kopijo** `main.cpp` (ne v repozitorij) doda `QTimer`, ki
  pokliče `CircuitWidget::self()->powerCircOn()` in `Circuit::self()->saveCircuit(pot)`. Nenaden
  `QApplication::quit()` nato sesuje izvirni `Pin::~Pin` ob uničenju scene (ni naša koda).
  V seji ni `rsync`: kopiraj s `cp -a` in nato `touch` spremenjene datoteke, sicer `make` vzame stare
  objekte. `.qm` za lokalno gradnjo: `lrelease` vseh `.ts` v `resources/qm`.
- Privzeti jezik je slovenščina (`main.cpp`); drug jezik v Nastavitvah, velja po ponovnem zagonu.

- Vse spremembe so preverjene le s prevodom in gradnjo; na pravem Windowsu je zadnje stanje preizkusil
  samo uporabnik na kratko (prevajanje blinka je delovalo po uporabi mape skice).
- Arduino za prevajanje potrebuje nameščen Arduino IDE z enkrat naloženim jedrom AVR.
