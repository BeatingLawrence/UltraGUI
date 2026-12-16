# TestAPP · UltraGUI Showcase

La TestAPP è una dimostrazione interattiva dei 17 widget della libreria. Le
vecchie pagine numerate e gli elementi posizionati a coordinate fisse sono
sostituiti da cinque sezioni con nome, spiegazioni e comandi di prova.

## Sezioni

| Sezione | Componenti | Cosa provare |
| --- | --- | --- |
| Pulsanti e stati | UGButton, UGToggle, UGLed, UGLogger | Pressione, toggle, stato automatico/manuale, hover, icona, pulsante disabilitato, lampeggio, LED indipendente, testo adattabile e registro degli eventi. |
| Selezioni e liste | UGButtonArray, UGSelector, UGScroll, UGPicker | Gruppi orizzontali/verticali, voci nascoste o disabilitate, cambio del pannello associato, scorrimento circolare, lista a comparsa con ID/dati, aggiunta manuale o automatica delle opzioni. |
| Valori e display | UGSlider, UGSegDisplay | Trascinamento e inserimento numerico, intervalli bipolari o positivi, reset a zero, unità, cifre intere/decimali, bordo, segno, NaN e infinito. |
| Grafici e segnali | UGPlotter, UGOscilloscope | Sinusoide, onda quadra, impulsi stretti, segnale composto, pausa/ripresa, zoom X/Y, storico, posizione del tempo zero, fondo scala, densità dei campioni ed esportazione PNG a densità 2×. |
| Caricamento e frame | UGLoadingBar, UGLoadingCircle, UGLoadingDots, UGLoadingSquares, UGFrame | Confronto delle dimensioni 64/48/32/20, progressione manuale/automatica, velocità, direzione, indicatori attivi/inattivi, titolo allineabile e lampeggio finito/continuo del frame. |

La precedente pagina 4 con tre pulsanti ridondanti è assorbita nella sezione
delle selezioni. La quarta sezione ora ospita i grafici.

Il selettore in alto e le frecce permettono di raggiungere qualsiasi sezione.
Tema chiaro/scuro, due accenti predefiniti e un selettore di colore personalizzato
sono sempre accessibili. Lo stile Qt Fusion mantiene coerenti anche i controlli
standard tra desktop e Android, senza dipendenze aggiuntive.

## Layout e touch

`mainwindow.ui` contiene soltanto la finestra, il layout principale e lo stack
delle sezioni. `mainwindow.cpp` gestisce tema, navigazione e dati dimostrativi;
`demopages.cpp` costruisce le pagine in C++. `demoui.h` raccoglie i riferimenti
non proprietari ai controlli e `demohelpers.h` le convenzioni comuni.

Tutti i controlli appartengono a layout. `FlowLayout`, un QLayout con
`heightForWidth`, adatta il numero delle colonne alla larghezza disponibile e
manda a capo i gruppi di comandi. La sua larghezza minima non dipende dal numero
di colonne precedentemente mostrato: una finestra desktop può quindi tornare
alla larghezza di un telefono.

Ogni sezione è una QScrollArea con `widgetResizable` e scorrimento verticale.
Non si nasconde contenuto orizzontale per simulare l'adattamento: i test
controllano che il contenuto rientri realmente nella viewport. I grafici hanno
un'altezza minima leggibile, i pulsanti principali un'altezza minima di 44 pixel
logici e le descrizioni vanno a capo. Le dimensioni fisse dei dodici indicatori
sono intenzionali, per confrontarne la resa: anche queste miniature sono
vincolate a layout.
Le etichette temporali all'estremità destra di UGPlotter vengono allineate
verso l'interno, così rimangono leggibili anche nei grafici stretti.

Lo scorrimento touch usa `QScroller::TouchGesture`, mantenendo mouse e rotella
su desktop. L'inerzia si arresta automaticamente quando la pagina viene nascosta.
Anche il popup di UGPicker supporta lo scorrimento touch e la rotella standard;
quando lo spazio sotto il controllo è insufficiente, si apre sopra e rimane
nell'area utile dello schermo. Si seguono le interfacce pubbliche Qt per
[layout adattivi](https://doc.qt.io/qt-6/layout.html) e
[aree scorrevoli](https://doc.qt.io/qt-6/qscrollarea.html).

## Hover e animazioni

L'hover di UGButton ora sfuma verso una tinta dell'accento: il colore di arrivo
mescola circa il 38% dell'accento con il colore Button della palette. Resta
distinto dallo stato attivo, che usa l'accento pieno. La durata dell'animazione
rimane invariata. Nella libreria l'hover resta opt-in; nella demo viene abilitato
per i pulsanti, con una casella per disabilitarlo sul pulsante di prova.

Le animazioni interne restano gestite automaticamente dai widget al cambio di
visibilità. La TestAPP controlla soltanto due produttori:

- il timer del picker, da un secondo, richiede anche l'opzione di aggiunta
  automatica e si arresta a 100 voci;
- il produttore da 50 ms alimenta il generatore solo nella sezione Grafici e la
  progressione solo nella sezione Caricamento, se la rispettiva opzione è attiva.

Entrambi si fermano quando la finestra è nascosta/minimizzata o l'app è sospesa.
Mettere in pausa l'acquisizione permette di esplorare il passato senza perdere
la posizione per l'arrivo di nuovi campioni. Cambiare la forma d'onda funziona
anche in pausa. Il font di UGLogger usa pixel logici in funzione dell'altezza
delle righe, evitando la dipendenza dalla conversione punti/pixel del display.

## Build e verifica

I preset `ultragui-debug`, `ultragui-release` e `testapp-debug` e le impostazioni
CMake Android preesistenti restano invariati. In Qt Creator si può usare il kit
Android già configurato, selezionando il target **TestAPP**. La UI non richiede
QML, asset esterni o nuovi moduli Qt.

La suite automatica comprende 11 test. Quello della demo verifica tutte le
sezioni a 320×640, 360×800, 600×960, 1040×820 e 900×420 pixel logici, il cambio
dei temi e l'aumento del font del 30%. Controlla larghezza della finestra,
viewport, limiti dei controlli, interazioni e arresto/ripresa dei timer. Un test
dedicato verifica l'hover accentato su sfondi chiari e scuri. Il test del picker
controlla apertura sopra il controllo, limiti dello schermo e selezione
dell'ultima voce dopo lo scorrimento touch.

Per generare anche le immagini delle pagine durante il controllo desktop:

```sh
cmake --preset testapp-debug -DULTRAGUI_BUILD_TESTS=ON
cmake --build build/testapp-debug --target UltraGUIRegressions UltraGUIDemoRegressions TestAPP --parallel
ctest --test-dir build/testapp-debug --output-on-failure
cmake -E env QT_QPA_PLATFORM=offscreen build/testapp-debug/tests/UltraGUIDemoRegressions /tmp/ultragui-showcase
```

Le verifiche desktop offscreen non sostituiscono il controllo su dispositivo:
su Android provare anche il trascinamento verticale delle pagine, i cursori, le
liste a comparsa, la rotazione e il ritorno dall'app in background. Le build
native Debug e Release vengono controllate anche per arm64-v8a con Qt 6.12.1.
