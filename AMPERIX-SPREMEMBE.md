# Spremembe glede na SimulIDE 1.1.0

Ta program je **spremenjena različica** programa SimulIDE 1.1.0 (avtor Santiago González in
sodelavci, https://simulide.com), izdana pod licenco GNU GPL v3 (datoteka `COPYING`). Izvirna koda je
v prvem commitu tega repozitorija (eeTools/SimulIDE-dev, posnetek 5b19d5e1 z dne 2024-01-21).
Vsaka spremenjena datoteka ima v glavi opombo »Spremenjeno za Amperix«.

## 2026-12-07

- **Elektrolitski kondenzator:** evropski simbol po IEC 60617 (pozitivna plošča prazna, negativna
  polna) in jasen znak + pri pozitivnem priključku (levi priključek, `lPin`). Nova ikona v knjižnici.
  Datoteke: `elcapacitor.cpp`, `src/icons/components/elcapacitor.png`.
- **Oznaka različice:** okno »O programu« navede prilagojeno različico; glava shranjene datoteke ima
  dodaten atribut `amperix="1"`, ki ga originalni SimulIDE prezre. Revizija je 2200 (številka je
  potrebna, sicer SimulIDE ob odprtju datoteko obravnava kot staro in premakne žice).
- **Gradnja za Windows:** delovni tok GitHub Actions (`.github/workflows/windows.yml`); v projektu
  sta za Windows izklopljena koraka s `;` (prevodi in kopiranje), ki ju izvede delovni tok.

- **Arduino brez nastavljanja poti:** če pot do Arduino IDE v nastavitvah prevajalnika ni nastavljena,
  jo program poišče sam: mapa `arduino` poleg `simulide.exe`, `%LOCALAPPDATA%\Programs\Arduino IDE`,
  `C:\Program Files\Arduino IDE`, `Program Files (x86)\Arduino` (Arduino 1.8). Ročno nastavljena pot
  ima prednost. Datoteke: `inodebugger.cpp`, `inodebugger.h`, `compiler.h`.

- **Prevajanje Arduino brez težav z mapo:** Arduino zahteva, da se mapa skice imenuje enako kot
  datoteka `.ino`. Če datoteka ni v taki mapi, jo program sam kopira v začasno mapo s pravim imenom
  (številke vrstic ostanejo enake). Študentu ni treba ustvarjati map.
- **Pregleden izpis prevajanja:** namesto surovega izpisa arduino-cli (z zastarelim opozorilom)
  program izpiše »Prevedeno brez napak«, porabo pomnilnika ali pa napake z vrstico, vrstico kode in
  namigom za najpogostejše napake. Napake in opozorila se še vedno označijo v urejevalniku.
  Datoteki: `inodebugger.cpp`, `inodebugger.h`.

- **LDR:** privzeto prikazan z drsnikom (kot v Tinkercadu), osvetljenost v luksih se izpiše ob elementu.
  Datoteka: `ldr.cpp`.
- **Termistor NTC:** v knjižnici se imenuje »Thermistor NTC«, na simbolu je oznaka NTC. Temperatura se
  nastavlja z drsnikom v območju -40...125 ºC (privzeto 25 ºC) in se izpiše ob elementu. Datoteka:
  `thermistor.cpp`.
- **Baterija:** dodani oznaki + (pri dolgi plošči) in - (pri kratki). Datoteka: `battery.cpp`.

Datoteke ostanejo združljive: originalni SimulIDE 1.1.0 jih odpre brez sprememb.

## 2026-12-15

- **Meritve v shranjeni datoteki:** ob shranjevanju (Shrani, Shrani kot) program pred `</circuit>`
  doda blok `<amperix format="amperix-sim1-meas/1" …>` z meritvami ob trenutku shranjevanja:
  - `meter`: vsak voltmeter, ampermeter, sonda (Probe) in merilnik frekvence (vrednost v osnovni
    enoti, decimalna pika);
  - `led`: ali LED vidno sveti (svetlost vsaj 10 %, tj. tok vsaj 1 % največjega) in povprečni tok;
  - `node`: napetost vsakega vozlišča z žico, podana z enim pinom komponente v vozlišču
    (samo med simulacijo; masa samo enkrat);
  - `serial`: zadnjih največ 500 znakov iz okna Output serijskega monitorja plošče (če je bil
    monitor odprt).
  Če simulacija ne teče, je `simulating="false"`, merilniki imajo vrednost 0, LED ne sveti, vozlišč ni.
  Besedilo je ubežano (`&lt;`, `&quot;`, `&#10;` …), zato je vsak zapis v eni vrstici in se nobena
  vrstica ne začne z `<item`: originalni SimulIDE 1.1 blok preskoči (ob shranjevanju z njim se izgubi).
  Format je dogovorjen z Amperixom (`docs/simulide-format.md`). Varnostna kopija (backup) bloka nima.
  Datoteke: nova `amperixmeas.cpp`, `amperixmeas.h`; spremenjene `circuit.cpp`, `meter.h`, `probe.h`,
  `freqmeter.h`, `serialmon.h`, `usartmodule.cpp`, `usartmodule.h`, `mcu.cpp`, `mcu.h`
  (samo branje vrednosti, delovanje elementov je nespremenjeno).

- **Meritve po ustavitvi simulacije:** tik pred ustavitvijo (preden simulator napetosti postavi na 0)
  program shrani posnetek meritev in električni odtis vezja (vezje brez atributov postavitve: položaj,
  zasuk, oznake, potek žic). Če študent simulacijo ustavi in vezje šele nato shrani, se zapišejo
  meritve zadnjega zagona, glava bloka pa ima `simulating="false" lastrun="true"` in čas zadnjega
  zagona. Če se je vezje po ustavitvi električno spremenilo (vrednost, element, žica), posnetek ne
  velja in se zapiše kot prej (ničle). Premik elementov posnetka ne razveljavi. Atribut `lastrun`
  je razširitev formata amperix-sim1-meas/1, ki jo stari razčlenjevalnik prezre.
  Datoteke: `amperixmeas.cpp`, `amperixmeas.h`, `circuit.cpp`, `circuit.h`, `simulator.cpp`.
- **Simbol LED po IEC 60617:** dioda (poln trikotnik, prečka) z dvema puščicama navzven, brez kroga.
  Ugasnjena LED je standardni črn simbol; ko sveti, se trikotnik in puščici obarvata v barvi LED,
  okoli pa je sij; oboje je sorazmerno svetlosti. Prevelik tok: rdeč obris; uničena LED: siva.
  Nova ikona v knjižnici. Datoteke: `led.cpp`, `led.h`, `src/icons/components/led.png`.
- **Slovenščina:** nov prevod vmesnika (`resources/translations/simulide_sl.ts`, 1098 nizov; slovar
  in skripta za posodobitev: `amperix_sl_slovar.py`) in prevod gradnikov Qt (`qt/qt_sl.ts`, iz
  prevodov Qt 5 (LGPL/GPL), z dodanimi standardnimi gumbi Da/Ne/Shrani/Prekliči). Slovenščina je
  privzeti jezik; drug jezik se izbere v Nastavitve → Program → Jezik (velja po ponovnem zagonu,
  program to sporoči). Slovaščina je v izbiri označena »Slovenčina (SK)«, da je ni mogoče zamenjati.
  Izvirnik prevodov Qt sploh ni naložil; zdaj se naložijo za izbrani jezik.
  Datoteke: `main.cpp`, `mainwindow.cpp`, `mainwindow.h`, `appdialog.cpp`, `appdialog.ui`,
  `application.qrc`.

## 2026-12-20

- **Dvopolni napetostni vir (DC):** nov element »Napetostni vir (DC)« na vrhu skupine Viri. Simbol je
  krog z oznakama + in − v notranjosti (kot v učbenikih; formalno simbol po ANSI/IEEE, IEC 60617 ima
  krog s črto v smeri vodnika, izbran je zaradi jasne polaritete). Znak − je vedno vodoraven, tudi ko
  je element zasukan.
  Napetost je vedno izpisana ob simbolu (privzeto 5 V), nastavi se v lastnostih. Električno je to
  baterija z notranjo upornostjo 0,001 Ω; v datoteko se zapiše kot `itemtype="Battery"` z dodatnim
  atributom `DcSource="true"`. Izvirni SimulIDE ga zato odpre kot baterijo (električno enako, le
  simbol je drug), Amperix pa ga že prepozna kot vir. Vezje z virom deluje tudi brez mase.
  Enopolni »viri« so v slovenskem prevodu preimenovani, da je jasno, da merijo proti masi:
  »Stalna napetost (proti masi)«, »Napajalna linija (proti masi)«, »Nastavljiva napetost (proti masi)«.
  Datoteke: `battery.cpp`, `battery.h`, `itemlibrary.cpp`, `application.qrc`,
  nova ikona `src/icons/components/dcsource.png`, prevod `simulide_sl.ts`, `amperix_sl_slovar.py`.
- **Napetosti vozlišč v vezju brez mase:** če vezje nima mase niti elementa, ki je vezan nanjo
  (enopolni vir, plošča, logika ...), so absolutne napetosti v simulatorju poljubne. Blok meritev jih
  takrat zapiše glede na negativni pol prvega vira (baterije). Datoteka: `amperixmeas.cpp`.

## 2026-12-21

- **Popravek sesutja pri risanju žice med simulacijo ali premorom:** ko je študent zaključil žico,
  SimulIDE ustavi simulacijo, še preden žici nastavi končni priključek. Posnetek meritev ob ustavitvi
  (2026-12-15) je takrat zapisal vezje z žico brez konca in program se je sesul. Med urejanjem vezja
  (risanje žice, nalaganje, brisanje, lepljenje) se posnetek zdaj zavrže; vezje se itak spreminja,
  zato meritve zadnjega zagona ne bi veljale. Datoteke: `circuit.cpp`, `amperixmeas.cpp`,
  `amperixmeas.h`.
- **Izhod meritve pri ampermetru in voltmetru:** tretji priključek (`outnod`, napetostni vir proti masi,
  ki ga v učbenikih ni) je privzeto skrit. V lastnostih elementa je nastavitev »Izhod meritve«, ki
  ga pokaže. Če je v datoteki na izhod priključena žica, ostane viden (stari primeri delujejo
  enako). Priključen izhod šteje kot referenca vezja pri zapisu napetosti vozlišč. Datoteke:
  `meter.cpp`, `meter.h`, `circuit.cpp`, `amperixmeas.cpp`, prevod `simulide_sl.ts`,
  `amperix_sl_slovar.py`.
- **Dioda: privzeti model 1N4148:** nova dioda iz knjižnice ima model 1N4148 (SPICE: Is = 2,52 nA,
  n = 1,752, Rs = 0,568 Ω), ki da pri 10–20 mA padec okoli 0,7 V (prej 0,59 V pri 15 mA, kar je
  študente spraševalo). Datoteke zapišejo ime modela, zato stare diode (»Diode Default«) ostanejo
  enake; izvirni SimulIDE model 1N4148 ne pozna, a ob nalaganju uporabi zapisane vrednosti
  parametrov. Datoteke: `diode.cpp`, `resources/data/diodes.model`.
- **Referenca 0 V v vezju brez mase (tudi v živem prikazu):** če so v vezju samo plavajoči elementi
  (baterija/vir DC, upori, kondenzatorji, tuljave, diode, LED, regulator, tipke, merilniki ...) in
  ni mase, Arduina ali enopolnega vira, simulator poveže negativni pol prvega vira (po `CircId`) z
  maso prek 1 mS. Sonde in napetosti vozlišč tako kažejo napetosti glede na minus vira in ne več
  poljubnih, nihajočih vrednosti (prej npr. −2,7 → −1,9 V na + polu 9 V vira). Tok skozi povezavo je
  ~0, ker je vezje zanka. Datoteke: `amperixmeas.cpp`, `amperixmeas.h`, `circuit.cpp`,
  `circuit.h`, `simulator.cpp`.
- **Slika vezja ob shranjevanju:** ob vsakem uspešnem ukazu Shrani in Shrani kot se poleg datoteke
  `.sim1` zapiše PNG z istim imenom (`osnovnoVezje.sim1` → `osnovnoVezje.png`); obstoječa slika se
  tiho prepiše. Pred slikanjem se pogled prilagodi tako, da je vidno celotno vezje (majhno vezje se
  poveča do 4x, da je berljivo), nato se posname samo območje z vezjem in majhnim robom, kot ga
  študent vidi na zaslonu (brez drsnikov in brez označb izbire; ne celo okno). Pogled ostane prilagojen (kot ukaz »prilagodi oknu«).
  Slika je omejena na 2000 px na daljši strani. Če okno ni vidno, se vezje izriše prek
  `Circuit::render` (kot veja SVG v »Save Circuit as Image«). Deluje med simulacijo in po njej. Slika
  se ne ustvari ob samodejnem varnostnem shranjevanju (`saveBackup`). Napaka pri sliki (mapa samo za
  branje, poln disk) samo zapiše opozorilo; datoteka `.sim1` je že shranjena in se ne spremeni.
  Pisanje je prek `QSaveFile`, zato napaka ne pusti polovične slike. Nastavitev »Shrani sliko ob
  shranjevanju« (Nastavitve programa, privzeto vključena) to izklopi. Vsebina `.sim1` in `REV_NO`
  ostaneta enaka. Datoteke: `circuit.cpp`, `circuit.h`, `circuitview.cpp`, `circuitview.h`,
  `component.cpp`, `connectorline.cpp`, `appdialog.cpp`, `appdialog.h`, `appdialog.ui`, prevod
  `simulide_sl.ts`, `amperix_sl_slovar.py`.
- **Lažje risanje žic:** priključek pod miško (v polmeru približno 12 slikovnih pik zaslona, ne glede
  na povečavo) se osvetli z zelenim krogom in pokaže ime v namigu (anoda (+), katoda (−), pozitivni
  pol (+), negativni pol (−), rdeča/črna sonda). Isti priključek dobi klik, zato ni ugibanja pri
  gostih priključkih; med risanjem se žica »prime« najbližjega priključka. Žico lahko narišeš tudi z
  vlečenjem (pritisk na priključku, spust na drugem); klik-klik in ogibi ostanejo. Klik na žico blizu
  priključka še vedno naredi razcepišče. Kazalec nad priključki in žicami je roka namesto križa. V
  vrstici stanja je med risanjem namig »Klikni priključek za konec · Esc prekliče«. Žica se že prej
  sama usmeri vodoravno/navpično (en ogib brez klikov). Datoteke: `circuit.cpp`, `circuit.h`,
  `pin.cpp`, `pin.h`, `connector.cpp`, `circuitwidget.cpp`, `circuitwidget.h`, prevod.
- **Opozorila za pogoste napake (slovensko):** med simulacijo (pregled ~2x na sekundo) se v okvirju
  v zgornjem levem kotu vezja pokažejo opozorila: kratek stik vira (+ in − povezana), LED brez upora
  (preobremenjena ali uničena), obrnjena LED (anoda na minusu, po ~1,5 s), nepovezan priključek
  dvopolne komponente, ampermeter vezan vzporedno z virom (tok nad 5 A). Okvir ne ujame klikov in ni
  del slike ob shranjevanju; ob ustavitvi simulacije se skrije. Nova datoteka `amperixwarn.cpp/.h`,
  klici v `simulator.cpp`, `circuitwidget.cpp`, `circuitview.cpp`; prevod `simulide_sl.ts`,
  `amperix_sl_slovar.py`.

# Changes from SimulIDE 1.1.0 (English)

Modified version of SimulIDE 1.1.0, GNU GPL v3. 2026-12-07: IEC 60617 electrolytic capacitor symbol
with a clear + sign; version marking (About dialog, `amperix="1"` in the file header, rev 2200);
Windows build workflow. 2026-12-15: measurement block
(meters, LEDs, node voltages, serial output) appended before `</circuit>` on save, including the
last run if the simulation was stopped before saving; IEC 60617 LED symbol with brightness display;
Slovenian translation (default language). 2026-12-20: two-terminal DC voltage source (circle with + and −;
stored as a Battery with `DcSource="true"`); node voltages of circuits without ground are written
relative to the source's negative terminal. 2026-12-21: fixed a crash when a wire was completed while
the simulation was running or paused (the stop snapshot no longer reads half-made wires); meter
measurement output pin hidden by default (option in properties); new diodes use the 1N4148 model (~0.7 V drop); circuits without ground get a 0 V reference
(negative terminal of the first source) in the live simulation too; a screenshot (PNG) of the window, fitted to
show the whole circuit (zoomed up to 4x and cropped to it), is written next to the .sim1 file on every Save / Save As (setting «Save image when saving»). Easier wiring (pin highlight and name, magnet, drag-to-wire, hint) and Slovenian warnings for common mistakes (short circuit, LED without resistor or reversed, unconnected terminal, ammeter in parallel). Files stay compatible with the original SimulIDE 1.1.0.
