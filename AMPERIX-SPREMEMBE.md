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

# Changes from SimulIDE 1.1.0 (English)

Modified version of SimulIDE 1.1.0, GNU GPL v3. 2026-12-07: IEC 60617 electrolytic capacitor symbol
with a clear + sign; version marking (About dialog, `amperix="1"` in the file header, rev 2200);
Windows build workflow. 2026-12-15: measurement block
(meters, LEDs, node voltages, serial output) appended before `</circuit>` on save. Files stay compatible with the original SimulIDE 1.1.0.
