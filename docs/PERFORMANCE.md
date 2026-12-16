# Prestazioni di UltraGUI e TestAPP

## Animazioni

I timer dei widget usano un unico tipo interno, `gui::detail::AnimationTimer`.
Ogni widget conserva il proprio timer, ma la cadenza di disegno è separata dal
tempo dell'animazione. `QElapsedTimer` misura il tempo visibile trascorso e
determina quanti passi logici della vecchia animazione eseguire. Restano quindi
invariati passi, arrotondamenti e curve di easing originari, comprese le velocità
approssimative storiche degli indicatori. Un evento in ritardo recupera il tempo
trascorso, senza rallentare l'animazione in proporzione ai frame persi.

`ULTRAGUI_MAX_FPS` è una variabile CMake, valida da 1 a 60, con default 60.
L'intervallo minimo è `ceil(1000 / FPS)` millisecondi: 17 ms a 60 FPS, 34 ms a
30 FPS. Si usa `Qt::PreciseTimer` per evitare risvegli anticipati. Il limite
riguarda i callback di animazione, non i disegni espliciti richiesti da input,
ridimensionamenti o `QWidget::render()`.

Il timer si arresta automaticamente quando il widget, anche tramite un antenato,
viene nascosto, quando la finestra è minimizzata, oppure quando l'applicazione
entra nello stato Qt Hidden/Suspended. I widget mai mostrati non avviano timer.
Alla ricomparsa riparte soltanto un'animazione ancora richiesta e il tempo
trascorso nascosto è escluso. Non occorre gestire i singoli widget nelle pagine
della TestAPP. Una finestra semplicemente coperta da un'altra finestra rimane
visibile secondo la semantica portabile di QWidget.

Le chiamate `repaint()` della libreria sono state sostituite da `update()`:
nessuna richiedeva un disegno sincrono. Qt può così accorpare richieste multiple
nello stesso passaggio dell'event loop; vedi la
[documentazione di QWidget](https://doc.qt.io/qt-6/qwidget.html#update).

## Disegno e grafici

- UGButton conserva font adattati e pixmap delle icone. UGToggle e UGFrame
  conservano le misurazioni dei titoli. Le chiavi comprendono testo, font e
  dimensioni; le icone considerano anche palette, stato e densità.
- UGLoadingCircle calcola la geometria al resize e l'ampiezza dell'arco al cambio
  di progressione. UGLoadingBar riutilizza i tracciati dello sfondo e della barra.
  UGLogger conserva il font delle righe; UGSegDisplay riutilizza la faccia finché
  valore, proprietà grafiche, dimensioni, font o palette non cambiano.
- UGPlotter e UGOscilloscope conservano griglia, assi e testi statici in cache
  raster. Le etichette temporali mobili di UGPlotter hanno una cache separata,
  alta solo 20 pixel logici. Palette, font, dimensioni, densità e modifiche alle
  scale invalidano i livelli interessati. La traccia si ricostruisce solo quando
  cambiano dati, finestra, scala o geometria.
- Le tracce dense conservano primo, minimo, massimo e ultimo punto di ciascuna
  colonna di pixel fisici, in ordine temporale. Non si applica una media: anche
  due picchi di segno opposto nella stessa colonna restano nella traccia. I dati
  originali rimangono nel buffer; le tracce sparse mantengono tutti i punti.
- `renderTo()` dei grafici evita cache raster e riduzione dei punti, mantenendo
  la risoluzione e i comandi vettoriali dell'esportazione. Ridimensionamenti e
  cambi di densità ricostruiscono le cache per la nuova risoluzione.

Le cache sono allocate al primo disegno e riutilizzate, anche dopo un cambio
pagina. Lo scambio è un consumo di memoria raster per widget in cambio di meno
calcoli: circa `larghezza × altezza × DPR² × 4` byte per livello completo,
più la piccola striscia temporale del plotter. Il picco di memoria non è stato
misurato.

## Timer dimostrativi della TestAPP

Sono gestiti soltanto due produttori dimostrativi: il timer da un secondo
aggiunge voci al picker solo nella sua pagina, se l'aggiunta automatica è attiva;
quello da 50 ms aggiorna esclusivamente la dimostrazione attiva. Le pagine senza dimostrazioni
periodiche non li tengono in esecuzione. Nascondere/minimizzare la finestra o
sospendere l'applicazione ferma entrambi.

La barra e gli indicatori circolari condividono la progressione nella nuova
sezione Caricamento. Le animazioni interne dei widget si sospendono e riprendono
automaticamente nella libreria. La [guida della showcase](SHOWCASE.md) descrive
la nuova organizzazione e i controlli disponibili.
I setter che ricevono valori invariati evitano aggiornamenti ridondanti.

## Verifiche

- macOS arm64, Qt 6.10.2: compilazione e collegamento di libreria e TestAPP sia
  Debug sia Release; undici test CTest per configurazione nella suite attuale.
- La stessa suite viene eseguita anche con `ULTRAGUI_MAX_FPS=30`: verifica che
  abbassare il refresh non riduca la velocità logica dell'animazione.
- I test coprono pausa/ripresa attraverso un antenato e una finestra minimizzata,
  animazioni mai mostrate o esplicitamente fermate, recupero dopo ritardi
  dell'event loop, indipendenza delle barre, cambio pagina della demo,
  conservazione dei picchi, invalidazione delle cache ed esportazione sparsa.
- Ventiquattro immagini statiche (UGPlotter, UGOscilloscope, UGFrame, UGButton,
  UGToggle, UGSegDisplay, ciascuno nei temi chiaro/scuro a DPR 1 e 2) sono confrontate con lo stato
  iniziale dell'intervento. I grafici usano tracce sparse: il confronto riguarda
  geometria, testi, colori e risultato statico, non una certificazione visiva di
  tutte le fasi delle animazioni.
- Android arm64-v8a, API 28, Qt 6.12.1 e NDK 30: compilazione e collegamento
  Debug e Release di `libUltraGUI_arm64-v8a.so` e `libTestAPP_arm64-v8a.so`.
  Restano intatte le modifiche CMake Android preesistenti. Non sono stati
  verificati packaging APK, installazione o esecuzione sul dispositivo.
- Windows e Linux conservano il percorso QWidget/QPainter in C++17 senza nuove
  dipendenze o rami specifici per piattaforma; le relative build non sono state
  eseguite in questo ambiente.

Le API pubbliche esistenti rimangono invariate. I nuovi campi privati cambiano
il layout delle classi: ricompilare insieme libreria e applicazioni che la usano.

## Benchmark misurati

Ambiente: macOS arm64, Qt 6.10.2, AppleClang 21, Release, backend Qt offscreen.
Il riferimento comprende le correzioni precedenti a questo intervento.
Il programma `benchmarks/performance.cpp` esegue dieci disegni di riscaldamento e
200 disegni misurati su QImage da 640 × 240 pixel. UGPlotter contiene 9.999
campioni; UGOscilloscope una finestra da 50.001 campioni, con picchi isolati.
Il caso statico ridisegna dati invariati, quello dinamico aggiunge un campione
al plotter o sposta il centro del frame dell'oscilloscopio.

Tre coppie di esecuzioni alternate. La tabella riporta la mediana delle
mediane e la mediana dei p95 delle tre esecuzioni; tempi in millisecondi.

| Caso | Mediana prima | Mediana dopo | p95 prima | p95 dopo | Riduzione della mediana |
| --- | ---: | ---: | ---: | ---: | ---: |
| UGPlotter statico | 1.284 | 0.383 | 1.409 | 0.393 | 70.1% |
| UGPlotter dinamico | 1.285 | 0.497 | 1.421 | 0.510 | 61.3% |
| UGOscilloscope statico | 3.451 | 0.452 | 3.571 | 0.461 | 86.9% |
| UGOscilloscope dinamico | 3.446 | 0.678 | 3.562 | 0.689 | 80.3% |

Nella prova da circa 1,2 secondi con dodici indicatori:

| Eventi Qt (mediana di tre esecuzioni) | Prima | Dopo |
| --- | ---: | ---: |
| Timer, indicatori visibili | 620 | 424 |
| Paint, indicatori visibili e contenitore | 1240 | 510 |
| Timer, indicatori nascosti | 620 | 0 |

Il p95 dell'heartbeat visibile da 10 ms è 11.34 ms prima e 12.16 ms dopo:
questa misura non dimostra un miglioramento della latenza; mostra che il loop
continua a servire eventi durante l'animazione. Le 24 immagini statiche
chiaro/scuro a DPR 1/2 erano identiche anche nei byte PNG nello stato misurato.
La successiva ristrutturazione della showcase ha modificato intenzionalmente
l'hover di UGButton e l'allineamento delle etichette temporali al margine destro
di UGPlotter per migliorarne la leggibilità negli schermi stretti.

I [risultati grezzi delle tre coppie di esecuzioni](../benchmarks/results/macos-arm64-offscreen.json)
includono ambiente, mediane, p95 e contatori per ogni prova.

Si misurano il costo CPU del disegno esplicito, gli eventi timer e un heartbeat
dell'event loop, non i frame presentati dal compositor. Il test di heartbeat da
10 ms controlla che l'event loop continui a rispondere mentre dodici indicatori
sono animati. Non sostituisce una verifica percettiva di fluidità o latenza touch.

## Benefici attesi e limiti

Su Android sono attesi meno risvegli CPU e meno lavoro raster, specialmente
quando la pagina con gli indicatori non è attiva. Risparmio energetico, consumo
di memoria, temperatura, fluidità touch e FPS reali non sono stati misurati su
Android. ADB non è stato utilizzabile nel sandbox per avviare il proprio server;
non si deduce da questo l'assenza di dispositivi collegati.

I risultati offscreen del desktop non vanno trasferiti numericamente a uno
smartphone. Per completarli occorre provare la TestAPP su dispositivo, alternare
le cinque pagine, cambiare tema e orientamento, minimizzare/ripristinare l'app e
raccogliere tempi dei frame e latenza di input sotto carico reale.

## Riproduzione

Impostare un kit Qt o `CMAKE_PREFIX_PATH`, quindi:

```sh
cmake --preset ultragui-release -DULTRAGUI_BUILD_TESTS=ON -DULTRAGUI_BUILD_BENCHMARKS=ON
cmake --build build/ultragui-release --target UltraGUIRegressions UltraGUIDemoRegressions UltraGUIPerformance TestAPP --parallel
ctest --test-dir build/ultragui-release --output-on-failure
cmake -E env QT_QPA_PLATFORM=offscreen build/ultragui-release/benchmarks/UltraGUIPerformance
```

Per verificare un altro limite, passare `-DULTRAGUI_MAX_FPS=30` alla
configurazione. Per salvare anche le immagini statiche di riferimento, passare
una directory come argomento a `UltraGUIPerformance`. Usare lo stesso programma
e le stesse condizioni su entrambi gli stati del sorgente per un confronto.
Le modalità `--snapshots directory` e `--compare directory-prima directory-dopo`
permettono di generare e confrontare soltanto le immagini, senza eseguire il
benchmark temporale.
