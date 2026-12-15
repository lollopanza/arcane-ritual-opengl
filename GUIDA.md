# Arcane Ritual

Progetto arcade 2D per il Midterm di Computer Graphics, sviluppato in C++17 e
OpenGL 3.3 Core Profile per Windows x64.

Il giocatore controlla un mago che raccoglie cinque rune, affronta spiriti con
proiettili magici e completa un rituale centrale. Spiriti e fiamme sono
modellati con due sagome distinte di curve cubiche di Hermite. Nove programmi
GLSL 330 Core gestiscono oggetti, sfondo, fiamme, spiriti, pentacolo,
onda del rituale ed effetti di postprocessing.

## Funzionalita disponibili

Questa versione apre una finestra ridimensionabile 1280 x 720 con un mago
controllabile tramite WASD all'interno di un'arena rettangolare. Il mago usa
soltanto primitive: testa circolare, mantello triangolare e corpo rettangolare,
cappello triangolare con tesa rettangolare, stivali, mani e bastone con gemma.
Le parti condividono tre geometrie GPU e hanno trasformazioni locali distinte.
Le primitive del mago vengono disegnate con il programma shader basic.

Il bastone oscilla rispetto all'impugnatura. Durante il movimento si animano
anche piedi e corpo; da fermo rimane un leggero movimento di respirazione.
La velocita e 220 unita al secondo, con diagonali normalizzate. Il bordo
dell'arena limita la posizione anche quando la finestra cambia dimensione.

SPACE lancia un proiettile dalla punta trasformata del bastone, nella direzione
dell'ultimo input di movimento valido. Prima di muoversi la direzione e verso
destra. Il mago puo sparare anche da fermo: ogni nuova pressione produce al
massimo un proiettile, con cooldown di 0,3 secondi. Mantenere SPACE premuto
non ripete lo sparo. Una pressione durante il cooldown viene ignorata e non
rimane in attesa: occorre rilasciare e premere nuovamente il tasto.

Cinque rune azzurre pulsano e oscillano nell'arena. Avvicinando il corpo del
mago a una runa, questa viene raccolta e scompare una sola volta. Il titolo
della finestra, l'HUD e la console mostrano il contatore `Rune: n/5`. Ogni runa
illumina il vertice corrispondente del pentacolo e cambia il colore di tutte
le fiamme, con una transizione di 0,35 secondi.

Cinque candele hanno fiamme che condividono una seconda mesh Hermite. Lo
shader dedicato ne anima oscillazione, scala, gradiente interno e luminosita,
con fasi diverse per candela. I sei colori sono arancione, giallo dorato,
verde acqua, blu, viola e bianco-violetto, rispettivamente da zero a cinque rune.

Il pentacolo centrale e disegnato sotto i personaggi, con cinque vertici e
un anello esterno. Dopo aver raccolto tutte le rune occorre tornare entro
60 unita dal centro e premere E per completare il rituale. La raccolta
dell'ultima runa e il solo ingresso nel pentacolo non attivano la vittoria.
Il titolo indica prima `TORNA AL PENTACOLO`, poi `PREMI E PER IL RITUALE`
quando il mago e abbastanza vicino; a rituale completato mostra **VITTORIA**.
Lo shader del pentacolo anima flussi luminosi lungo le linee e una scia che
percorre l'anello. L'intensita cresce con le rune; completare il rituale
genera una sola onda circolare che si espande per 2,2 secondi.

Quattro spiriti con sagoma Hermite e bordo inferiore concavo percorrono
traiettorie ellittiche. Uno shader dedicato ne anima trasparenza, foschia e
bagliore. Un proiettile che li colpisce viene consumato e ne disabilita subito
le collisioni. Gli occhi scompaiono e il corpo si dissolve in 0,45 secondi,
fermo nella posa del colpo. La riapparizione attende almeno 5 secondi dal
colpo e una distanza sicura dal mago, poi concede 0,8 secondi di grazia.

Il mago parte con tre vite. Il contatto con uno spirito attivo toglie una vita,
con feedback rosso e lampeggio; l'invulnerabilita di 1,2 secondi impedisce danni
ripetuti immediati. Titolo e console mostrano rune e vite. A zero vite il titolo
indica **SCONFITTA**. Dopo vittoria o sconfitta movimento, sparo e simulazione
degli spiriti vengono bloccati; continuano le animazioni decorative. ESC resta
disponibile; per una nuova partita chiudere e riaprire l'applicazione.

Lo sfondo usa un secondo programma shader dedicato: gradiente viola/nero,
alone radiale al centro del mondo, pulsazione luminosa, variazione cromatica
e leggere onde di foschia. Tutto e procedurale, senza texture. Il tempo viene
misurato in secondi dall'avvio della scena; l'animazione prosegue anche mentre
la finestra e minimizzata e riprende al tempo corrente quando viene ripristinata.

La proiezione ortografica mantiene le proporzioni al ridimensionamento,
espandendo il mondo visibile sull'asse necessario. Le coordinate del mondo
hanno origine al centro e asse Y verso l'alto; l'area di riferimento misura
1280 x 720 unita. ESC e il pulsante di chiusura terminano l'applicazione.
La console mostra versione OpenGL, renderer e versione GLSL.

L'HUD nella finestra mostra rune raccolte, cinque simboli di progresso e vite
residue. In basso sono sempre visibili i comandi, lo stato dell'incantesimo
e una barra di ricarica. Un suggerimento indica quando raccogliere le rune,
tornare al pentacolo o premere E. Raccolta, danno e spirito respinto hanno
messaggi temporanei; il danno produce una vignettatura rossa sfumata. Vittoria e
sconfitta mostrano un pannello centrale e oscurano la scena.

L'interfaccia segue i bordi della finestra, mantiene le proporzioni e resta
separata dalla proiezione del mondo. Testi e indicatori sono geometrie OpenGL:
non servono texture, font esterni o librerie aggiuntive. Non e presente un
riavvio interno; ESC chiude il gioco e una nuova esecuzione avvia una partita.

Il bloom diffonde la luce emessa da fiamme, rune, incantesimi, spiriti e
vertici attivi. La scena viene composta prima dell'HUD, che resta nitido.
Gli effetti non richiedono immagini o texture su disco: le texture HDR del
postprocessing sono create dalla GPU e ridimensionate insieme alla finestra.

## Requisiti

- Windows x64 e driver grafico con supporto OpenGL 3.3 Core Profile.
- Visual Studio 2022 **17.8 o successivo**, oppure Visual Studio 2026.
- Carico di lavoro **Sviluppo di applicazioni desktop con C++**, con strumenti
  MSVC x64/x86 e un Windows 10/11 SDK completo.
- Toolset v143 per Visual Studio 2022 oppure v145 per Visual Studio 2026.
- Visual Studio Code e facoltativo: serve come editor e terminale.

Se mancano questi componenti, aprire **Visual Studio Installer**, scegliere
**Modifica** sull'installazione e selezionare il carico di lavoro indicato.
La sola presenza dell'IDE o di MSBuild non comprende necessariamente il
compilatore C++ e il Windows SDK.

Sono supportati anche i Build Tools equivalenti per compilare da terminale.
Non sono richiesti CMake, MinGW, GCC, WSL, Python o gestori di pacchetti.

## Dipendenze incluse

Le librerie necessarie sono gia presenti in `external/`; compilazione e avvio
non richiedono download o generazione di codice.

| Libreria | Versione | Contenuto incluso |
|---|---|---|
| GLFW | 3.4 | Header, DLL Windows x64 e import library Visual C++ 2022 |
| GLAD | 2.0.8 | Sorgente C e header generati per OpenGL 3.3 Core, senza estensioni |
| GLM | 1.0.1 | Header della distribuzione ufficiale |

GLFW viene collegato tramite `glfw3dll.lib`, con `GLFW_DLL` definito nel
progetto. La build copia automaticamente `glfw3.dll` accanto all'eseguibile.
GLAD viene compilato come C nello stesso progetto; GLM e header-only.
Dear ImGui non e necessario per questa versione.

Origini delle distribuzioni:

- [GLFW 3.4 Windows x64](https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip).
- [GLM 1.0.1](https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip).
- [Generatore ufficiale GLAD](https://gen.glad.sh/), versione 2.0.8:
  generatore C/C++, API `gl:core=3.3`, nessuna estensione e tutte le opzioni
  disattivate. Il caricamento usa `gladLoadGL` e `glfwGetProcAddress`.

SHA-256 degli archivi utilizzati:

```text
GLFW  54efa829400f2a0537f742b2b3bdd74e437bb4f2f048e4b7d3c5557d11a611e6
GLM   09c5716296787e1f7fcb87b1cbdbf26814ec1288ed6259ccd30d5d9795809fa5
GLAD  c790664c52da0d2b0d130cd7637624e68afd1705dc028279e920997e546cd175
```

GLAD e incluso gia generato: il servizio web usa specifiche aggiornabili e
una nuova generazione potrebbe produrre un archivio con hash diverso.

Le licenze sono conservate in `external/glfw/LICENSE.txt`,
`external/glm/LICENSE.txt`, `external/glad/LICENSE.txt` e
`external/glad/APACHE-2.0.txt`. La licenza GLFW, distribuita come `LICENSE.md`,
e conservata integralmente con estensione `.txt`.

## Compilazione ed esecuzione in Visual Studio

1. Aprire `ArcaneRitual.sln` in Microsoft Visual Studio.
2. Selezionare **Debug | x64** o **Release | x64**.
3. Impostare **ArcaneRitual** come progetto di avvio, se necessario.
4. Premere **F5** oppure **Ctrl+F5**.

Il progetto usa C++17 e percorsi relativi. Seleziona v143 o v145 in base alla
versione di Visual Studio, salvo un toolset specificato esplicitamente.
L'IDE non richiede l'esecuzione preventiva di script.

Gli output vengono scritti in `bin/x64/Debug/` o `bin/x64/Release/`;
gli intermedi in `obj/x64/Debug/` o `obj/x64/Release/`.
La directory di lavoro del debugger coincide con quella dell'eseguibile.
La build copia i quattordici file GLSL di `ArcaneRitual/shaders/` nella
sottocartella `shaders/` dell'output,
anche quando i sorgenti C++ sono gia aggiornati. I file GLSL vengono compilati
e collegati dal driver OpenGL all'avvio; gli errori riportano il percorso e
il log del driver.

Per avviare manualmente l'eseguibile da terminale, usare come directory di
lavoro `bin/x64/Debug/` oppure `bin/x64/Release/`. F5, Ctrl+F5 e `avvia.cmd`
impostano gia questa directory.

## Avvio con avvia.cmd

Fare doppio clic su `avvia.cmd`, oppure dal terminale PowerShell integrato in
Visual Studio Code eseguire:

```powershell
.\avvia.cmd
```

Lo script trova Visual Studio tramite `vswhere`, verifica la presenza dei
componenti MSVC e MSBuild, compila `ArcaneRitual.sln` in Debug x64 e avvia
il programma soltanto dopo una compilazione riuscita. Interroga il progetto
per determinare il percorso effettivo dell'eseguibile e imposta la directory
di lavoro. In caso di errore mostra un messaggio e attende un tasto.

La query del percorso utilizza `-getProperty`, disponibile da MSBuild 17.8.
Lo script richiama lo stesso sistema di build usato dall'IDE.

## Controlli

| Tasto | Funzione disponibile |
|---|---|
| W | Movimento verso l'alto |
| A | Movimento verso sinistra |
| S | Movimento verso il basso |
| D | Movimento verso destra |
| SPACE | Un incantesimo per nuova pressione, se il cooldown e terminato |
| E | Completa il rituale vicino al centro, dopo aver raccolto tutte le rune |
| ESC | Chiusura |

Le combinazioni di tasti consentono il movimento diagonale; direzioni opposte
si annullano. L'input di movimento e ignorato quando la finestra non ha il focus.
SPACE ed E agiscono soltanto su una nuova pressione: ripetizione del sistema
operativo e ripristino del focus non generano ulteriori attivazioni. Tenere E
premuto mentre si raggiunge il centro non completa il rituale: occorre
rilasciarlo e premerlo nuovamente. Dopo vittoria o sconfitta WASD, SPACE ed E
sono ignorati, mentre ESC chiude il gioco.

## Organizzazione

- `ArcaneRitual/src/main.cpp`: ingresso, gestione degli errori e codice d'uscita.
- `ArcaneRitual/src/core/Application.h` e `.cpp`: proprieta della finestra,
  inizializzazione OpenGL, ciclo eventi, delta time, coordinamento di gioco
  e rendering, rilascio GLFW.
- `ArcaneRitual/src/core/Input.h` e `.cpp`: lettura GLFW di WASD ed ESC,
  rilevamento della nuova pressione di SPACE/E e cronologia di input per finestra.
- `ArcaneRitual/src/core/GameConfig.h`: dimensioni della finestra e del mondo,
  arena, velocita e margini del mago, delta time massimo, cooldown, proiettili,
  rune, vite, invulnerabilita, spiriti, candele, pentacolo, shader e colore di pulizia.
- `ArcaneRitual/src/graphics/MeshData.h` e `.cpp`: vertici e indici sulla CPU,
  con controllo di coordinate finite e indici validi.
- `ArcaneRitual/src/graphics/ShapeGenerator.h` e `.cpp`: rettangolo, triangolo,
  cerchio, glifo runico, pentacolo e sagome Hermite condivise di spiriti e fiamme.
- `ArcaneRitual/src/graphics/HermiteCurve.h` e `.cpp`: nodi, tangenti, funzioni
  base, derivata e campionamento di spline cubiche chiuse, senza chiamate OpenGL.
- `ArcaneRitual/src/graphics/Triangulation.h` e `.cpp`: pulizia e validazione
  dei contorni semplici senza fori, orientamento ed ear clipping per forme concave.
- `ArcaneRitual/src/graphics/Geometry.h` e `.cpp`: proprieta di VAO, VBO ed EBO,
  caricamento statico dei dati e disegno indicizzato.
- `ArcaneRitual/src/graphics/Shader.h` e `.cpp`: lettura, compilazione e link
  GLSL, uniform matriciali, vettoriali e scalari, rilascio del programma.
- `ArcaneRitual/src/graphics/Renderer.h` e `.cpp`: viewport, proiezione
  ortografica, blending, disegno dello sfondo e delle istanze visibili, scelta
  dei programmi per materiale, livelli terreno/oggetti/effetti e passaggio HUD.
- `ArcaneRitual/src/graphics/BackgroundRenderer.h` e `.cpp`: programma shader
  dello sfondo, rettangolo statico che copre il viewport e uniform temporali.
- `ArcaneRitual/src/graphics/PostProcessor.h` e `.cpp`: proprieta dei framebuffer
  e delle texture HDR, estrazione luminosa, blur separabile, composizione
  del bloom e vignettatura del danno, con rilascio automatico delle risorse.
- `ArcaneRitual/src/scene/GeometryInstance.h`: identificatore della geometria,
  model matrix, colore, visibilita, materiale, livello, fase di animazione,
  avanzamento dell'effetto ed emissione luminosa.
- `ArcaneRitual/src/scene/Scene.h` e `.cpp`: proprieta delle geometrie condivise
  e delle istanze, accessibili tramite identificatori stabili.
- `ArcaneRitual/src/game/Player.h` e `.cpp`: assemblaggio del mago, posizione,
  direzione corrente e ultima direzione valida, animazione, pivot e punta
  del bastone, cooldown, lancio, vite, invulnerabilita e feedback di danno.
- `ArcaneRitual/src/game/Projectile.h` e `.cpp`: stato e trasformazioni di ogni
  proiettile, direzione immutabile durante il volo, scadenza e disattivazione.
- `ArcaneRitual/src/game/Rune.h` e `.cpp`: posizione, animazione e raccolta
  idempotente di una runa, con riferimento alla geometria condivisa.
- `ArcaneRitual/src/game/Collision.h` e `.cpp`: rilevamento puro delle collisioni
  circolari e dei contatti lungo il moto relativo fra frame, separato dalle risposte.
- `ArcaneRitual/src/game/Spirit.h` e `.cpp`: traiettoria periodica, trasformazioni,
  stato attivo, eliminazione temporanea, attesa e ritorno sicuro dello spirito.
- `ArcaneRitual/src/game/Ritual.h` e `.cpp`: contatore autorevole delle rune,
  stato dei cinque vertici, pentacolo, candele e fiamme condivise, transizione
  della palette, verifica della distanza e completamento del rituale.
- `ArcaneRitual/src/game/Game.h` e `.cpp`: creazione delle primitive condivise,
  giocatore, arena, gruppo di proiettili riutilizzabili, rune, raccolta e rituale.
  Coordina spiriti, risposte alle collisioni, interazione E e stati di partita.
- `ArcaneRitual/src/ui/BitmapFont.h` e `.cpp`: glifi originali 5 x 7 per
  lettere maiuscole, numeri e simboli dell'interfaccia, trasformati in quad.
- `ArcaneRitual/src/ui/Hud.h` e `.cpp`: scena dell'interfaccia, contatori,
  indicatori, ricarica, notifiche e pannelli finali, con lettura dello stato
  del gioco senza modificarne le regole.
- `ArcaneRitual/shaders/basic.vert` e `basic.frag`: trasformazione dei vertici
  e colore uniforme per istanza, in GLSL 330 Core.
- `ArcaneRitual/shaders/background.vert` e `background.frag`: sfondo
  procedurale animato, in GLSL 330 Core.
- `ArcaneRitual/shaders/flame.vert` e `flame.frag`: deformazione temporale
  delle fiamme e colore del rituale, in GLSL 330 Core.
- `ArcaneRitual/shaders/effect.vert`: trasformazione e coordinate locali
  condivise da spiriti, pentacolo e onda; i tre fragment shader sono
  `spirit.frag`, `ritual.frag` e `shockwave.frag`.
- `ArcaneRitual/shaders/postprocess.vert`: rettangolo a schermo e coordinate UV,
  condiviso da `bloom_extract.frag`, `bloom_blur.frag` e `postprocess.frag`.
- `external/`: dipendenze e licenze.

Le istanze non possiedono buffer GPU. I buffer vengono creati
all'inizializzazione e riutilizzati a ogni
frame. Il vertex shader calcola `uProjection * uModel * posizioneLocale`.
Le trasformazioni locali del mago sono composte come `T * R * S`, quindi
moltiplicate per la trasformazione globale del personaggio.

Il bastone usa `Mcorpo * T(pivot) * R(angolo)` come matrice padre. Le geometrie
di asta e gemma sono espresse rispetto all'impugnatura: la rotazione avviene
attorno alla mano. La punta del bastone viene trasformata dalla stessa matrice
usata per disegnarlo, senza coordinate globali aggiunte manualmente.

`Input` produce un vettore grezzo con componenti in `[-1, 1]`. `Player` lo
normalizza solo quando non nullo e integra `posizione += direzione * velocita
* deltaTime`. L'ultima direzione valida parte verso destra e resta memorizzata
anche dopo il rilascio dei tasti. L'animazione distingue sosta e cammino; al
bordo, quando la posizione non cambia, il mago torna all'animazione di sosta.

L'arena va da `(-580, -300)` a `(580, 300)` nelle coordinate del mondo.
Margini visivi di 110 unita su X e 94 su Y mantengono all'interno anche cappello
e bastone durante il lancio orizzontale: il centro del giocatore viene limitato
a `[-470, 470]` e `[-206, 206]`. Questi margini non sono il collider per la
raccolta, che usa un cerchio di raggio 24 attorno alla posizione del mago.

Il movimento viene aggiornato prima della richiesta di attacco. All'inizio
del lancio il bastone si orienta verso la direzione memorizzata, ruota brevemente
attorno all'impugnatura e torna alla posa di riposo. Il proiettile copia la
direzione e nasce nella posizione calcolata da `staffTipWorld()`, usando la
stessa posa del rendering. I movimenti successivi del mago non cambiano il volo.

I proiettili avanzano con `Pnuova = Pprecedente + D * velocita * deltaTime`:
velocita 520 unita al secondo, raggio 7 e vita massima 2,5 secondi. Uscita
dall'arena o scadenza li rendono inattivi e invisibili. Le 16 istanze logiche
vengono create all'avvio, ciascuna con nucleo e alone che condividono la mesh
circolare esistente. Sparare riattiva un elemento libero, senza creare VAO,
VBO, EBO o nuove istanze della scena.

Le cinque rune condividono una sola mesh composta da segmenti rettangolari.
Ciascuna ha posizione, fase, pulsazione, lieve rotazione e model matrix proprie.
Le collisioni usano la posizione animata e verificano
`distanzaAlQuadrato <= (raggioMago + raggioRuna)^2`, con raggio runa 18.
`Collision` rileva il contatto; `Game` gestisce scomparsa e avanzamento del
rituale. Una runa raccolta e esclusa dalle raccolte successive.

`Ritual` conserva il contatore e i cinque vertici; ogni raccolta attiva il
vertice associato alla runa. Il colore passa al nuovo stato in 0,35 secondi
tramite `mix(colorePrecedente, coloreObiettivo, tempo / durata)` e viene
inviato allo shader di ciascuna fiamma con `uFlameColor`. Raccogliere un'altra
runa durante la transizione usa il colore corrente come nuova partenza.
Nessuna raccolta ricostruisce mesh o buffer.

Il pentacolo usa i vertici `P_i = (cos(a_i), sin(a_i))`, con
`a_i = pi/2 + 2*pi*i/5`, scalati di 130 unita e traslati nel centro del rituale.
Cinque segmenti rettangolari collegano `P_i` a `P_(i+2)`; un anello e composto
da coppie di triangoli. Gli incroci della stella non sono passati alla
triangolazione di contorni semplici. I cinque punti luminosi e i loro aloni
riutilizzano la mesh circolare. Il livello `Ground` mantiene queste geometrie
sotto il mago e gli altri oggetti, indipendentemente dall'ordine di creazione.

`Ritual::canComplete` richiede cinque rune, rituale non completato e
`distanzaAlQuadrato <= 60^2` fra mago e centro. `Game` chiama `tryComplete`
soltanto su una nuova pressione di E; al successo entra in `GameState::Won`,
arresta l'attacco del mago e disattiva i proiettili. Le regole restano sulla
CPU; gli shader ricevono soltanto parametri visivi.

`Application` misura il delta time con `glfwGetTime()` e lo limita a 0,1 secondi
per evitare salti dopo blocchi della finestra o pause del debugger. Durante
la minimizzazione il movimento e sospeso e il riferimento temporale viene
aggiornato: il tempo della pausa non viene recuperato come movimento al ripristino.
La velocita e indipendente dal frame rate finche il passo non supera tale limite.

## Curve di Hermite e triangolazione

`HermiteCurve::Knot` associa a ogni nodo una posizione e una tangente esplicita.
Ogni tratto usa `H(t) = h00*P0 + h10*T0 + h01*P1 + h11*T1`, per `t` in `[0,1]`,
con `h00 = 2t^3-3t^2+1`, `h10 = t^3-2t^2+t`, `h01 = -2t^3+3t^2` e
`h11 = t^3-t^2`. La funzione `derivative` permette di verificare le tangenti
agli estremi. Gli intervalli parametrici hanno durata uguale; usare lo stesso
nodo e la stessa tangente per i due tratti adiacenti garantisce continuita C1,
anche fra ultimo e primo tratto della spline chiusa.

La sagoma dello spirito usa dieci nodi, quella della fiamma otto; entrambe
usano sedici campioni per tratto. Ogni tratto include il punto iniziale ed
esclude quello finale, evitando duplicati ai raccordi. Il contorno viene
chiuso implicitamente dall'ultimo punto al primo.

`Triangulation` lavora su una copia normalizzata in doppia precisione: rimuove
duplicati consecutivi e punti collineari ridondanti, rifiuta autointersezioni,
contatti fra lati non adiacenti e area nulla. Porta il contorno in orientamento
antiorario e taglia progressivamente triangoli convessi che non contengono
altri vertici. Il bordo concavo dello spirito richiede questo riempimento;
il ventaglio del cerchio rimane limitato a quella primitiva convessa.

Calcolo delle curve e triangolazione producono soltanto `MeshData` sulla CPU.
Il risultato viene caricato una volta da `Geometry` e riutilizzato dalle
istanze della stessa sagoma. Negli spiriti movimento, oscillazione e scala
aggiornano soltanto le model matrix; gli occhi riutilizzano la mesh circolare.

La fiamma e ancorata allo stoppino in `(0,0)` e ha altezza locale unitaria.
La model matrix `T * S` ne stabilisce posizione e dimensione di 28 x 46 unita.
Nel vertex shader le scale oscillano con `1 + 0.04*sin(3.1*t+fase)` su X e
`1 + 0.06*sin(2.7*t+fase)` su Y. Lo spostamento laterale
`0.07*altezza^2*sin(2.4*t+fase)` piega la punta lasciando fissa la base.
Il fragment shader combina colore uniforme, gradiente, nucleo caldo,
pulsazione luminosa e trasparenza. `uTime` usa i secondi trascorsi dall'avvio;
`uPhase` distingue le cinque istanze senza duplicare la geometria.

## Combattimento e riapparizione

I collider sono cerchi di raggio 22 per il mago e 27 per gli spiriti: approssimano
il corpo, mentre cappello e bastone restano elementi visivi. Le traiettorie
seguono `centro + ampiezza * (cos(angolo), sin(angolo))`, con angolo aggiornato
in secondi e parametri individuali. Le geometrie restano immutate.

Per i proiettili `Collision::sweptCircles` usa il moto relativo dei due centri
nel frame. Cerca il primo `t` in `[0,1]` che soddisfa
`|separazioneIniziale + velocitaRelativa*t|^2 = (raggioA+raggioB)^2`.
Questo rileva anche attraversamenti fra due posizioni campionate. Le orbite
curve sono approssimate con un segmento durante ciascun passo di simulazione.
`Game` sceglie il primo spirito incontrato e consuma il proiettile una sola volta.

Il tratto percorso dal proiettile viene limitato alla sua vita residua e al
confine dell'arena. La frazione di frame percorsa limita anche l'intervallo
considerato per il bersaglio: un colpo prima della scadenza resta valido, senza
controllare porzioni di traiettoria successive alla disattivazione.

Uno spirito colpito non partecipa subito piu alle collisioni. Gli occhi vengono
nascosti e il corpo completa una dissolvenza di 0,45 secondi; la model matrix
resta quella del colpo. La sua orbita continua ad avanzare nello stato logico. Dopo cinque
secondi puo riapparire solo ad almeno 90 unita dal mago; se troppo vicino, resta
inattivo e riprova negli aggiornamenti successivi. Al ritorno non infligge
danni per 0,8 secondi. Mesh e istanze vengono riutilizzate.

Le collisioni proiettile-spirito vengono risolte prima del contatto mago-spirito.
`Player::receiveDamage` consuma una vita solo se il mago e vivo e non invulnerabile.
A zero vite `GameState::Lost` disattiva i proiettili e blocca movimento,
attacchi e spiriti, come `GameState::Won`. Sfondo, fiamme e pulsazione del
rituale continuano la propria animazione decorativa.

`Game`, `Scene` e `Renderer` vivono nel ciclo applicativo e vengono distrutti anche in
caso di eccezione prima della finestra: il contesto OpenGL resta valido durante
il rilascio di buffer e programmi shader. In Debug il renderer controlla anche
la presenza di errori OpenGL al termine del disegno.

Lo sfondo viene disegnato prima degli oggetti, con alpha pari a 1. Il suo
rettangolo occupa l'intervallo `[-1, 1]` in coordinate clip; il vertex shader
usa l'inversa della proiezione ortografica per ricavare le coordinate del mondo.
Questo mantiene l'alone centrato nell'origine e circolare anche al cambio
del rapporto d'aspetto. La matrice inversa viene ricalcolata al ridimensionamento.

Il fragment shader normalizza le distanze rispetto all'altezza di riferimento
del mondo e applica una caduta gaussiana `exp(-4 * r * r)`. Il fattore
`0.5 + 0.5 * sin(1.1 * uTime)` controlla la pulsazione; una seconda sinusoide
piu lenta interpola due tonalita viola. `Application` fornisce il tempo tramite
`glfwGetTime() - startTime`; i moduli grafici ricevono il valore senza dipendere
da GLFW. Ogni frame cambiano le uniform, mentre i buffer GPU restano invariati.

## Shader degli effetti e bloom

Il rendering del mondo scrive in due attachment `RGBA16F`: colore della scena
ed emissione luminosa. Ogni fragment shader produce entrambi gli output;
gli oggetti ordinari hanno emissione nulla. Rune, proiettili e vertici attivi
usano `GeometryInstance::emission`, mentre fiamme, spiriti, pentacolo e onda
calcolano l'emissione nel proprio shader. Un oggetto opaco puo quindi coprire
anche la luce degli oggetti che si trovano dietro.

`PostProcessor` estrae le emissioni luminose con una soglia morbida, le riduce
a meta risoluzione e applica sei passaggi alternati orizzontali/verticali
di blur gaussiano a nove campioni. Due texture vengono alternate per evitare
di leggere e scrivere nello stesso attachment. La composizione somma la
luce sfocata alla scena con intensita 0,65 e comprime i picchi luminosi.
Il colore di base resta invariato nelle zone senza emissione.

I framebuffer sono controllati con `glCheckFramebufferStatus`; gli stessi
oggetti GPU vengono riutilizzati fra i frame e lo storage cambia solo al
ridimensionamento. Dimensioni dispari e framebuffer di un pixel mantengono
target di blur validi. Il passaggio finale ripristina il framebuffer di
destinazione e il blending prima di disegnare l'HUD.

Il danno usa la stessa composizione finale: una funzione `smoothstep` della
distanza dal centro aumenta la tinta rossa verso i bordi. `Hud` fornisce
l'intensita, che scende da uno a zero in mezzo secondo dopo la perdita di
una vita. Il centro e i testi dell'HUD rimangono leggibili.

Lo shader degli spiriti combina foschia sinusoidale e rumore interpolato
nelle coordinate locali. `uDissolve` avanza da zero a uno in 0,45 secondi:
una soglia progressiva apre zone trasparenti con margini luminosi. Lo stato
logico e gia inattivo; `updateVisual` permette alla dissolvenza di terminare
anche dopo vittoria o sconfitta, senza riprendere il movimento degli spiriti.

Nel pentacolo `atan(y,x)` definisce una scia che percorre l'anello e
`sin(25*r-4*t)` anima l'energia lungo le linee. `uProgress` e il rapporto fra
rune raccolte e cinque. L'onda finale usa invece la distanza dal centro:
`exp(-((2*lunghezza(posizioneLocale)-uProgress)/0.018)^2)` produce l'anello.
`Ritual` lo avvia solo dopo il completamento, ne aggiorna il tempo per
2,2 secondi e lo nasconde alla fine. Durante l'espansione la schermata di
vittoria passa gradualmente al suo oscuramento definitivo.

## Interfaccia e coordinate schermo

`Hud` possiede una `Scene` distinta da quella del mondo. `BitmapFont` genera
le mesh delle scritte all'avvio; contatori e messaggi hanno varianti gia
caricate. Cambiare un numero o mostrare VITTORIA modifica soltanto visibilita,
colore e model matrix. Non vengono ricostruiti buffer durante il gioco.

Il renderer disegna prima il mondo, poi l'HUD con lo stesso programma basic
e una proiezione ortografica con origine in alto a sinistra e asse Y verso
il basso. Per un framebuffer `W x H`, il fattore
`s = min(W/1280, H/720)` definisce una superficie logica `W/s x H/s`.
Questo conserva le proporzioni dei glifi e permette di ancorare i pannelli
ai bordi anche con finestra verticale o panoramica. Nelle finestre piccole
i testi si riducono insieme agli indicatori; per maggiore leggibilita e
consigliata la dimensione iniziale 1280 x 720.

La barra dell'incantesimo legge il cooldown effettivo del mago:
`carica = clamp(1 - tempoResiduo/0.3, 0, 1)`. LANCIO, RICARICA e PRONTO
distinguono animazione di attacco, attesa e disponibilita. Le notifiche
osservano variazioni di rune, vite e stato degli spiriti; i rispettivi timer
avanzano con il delta time. Negli eventi simultanei il danno ha priorita
sulle raccolte e sui colpi.
Vittoria e sconfitta dipendono esclusivamente da `GameState`.

## Verifica e problemi comuni

La compilazione e l'esecuzione grafica devono essere verificate con la
toolchain e il driver richiesti. La sola presenza dell'IDE non garantisce
che il carico di lavoro C++ sia installato.

La configurazione verificata usa Visual Studio 2026 Community 18.0, MSVC
14.51 (v145), Windows SDK 10.0.26100.0 e driver AMD Radeon con contesto
OpenGL 3.3 Core. I controlli eseguiti comprendono:

| Verifica | Esito |
|---|---|
| Compilazione MSVC Debug e Release x64 | Riuscita senza errori o avvisi |
| F5 e Ctrl+F5 dall'IDE Visual Studio | Avvio e chiusura con codice 0, verificati tramite automazione dell'IDE |
| `avvia.cmd` | Compilazione, avvio dell'HUD e chiusura con codice 0 |
| Movimento e animazione | Diagonali, limiti e risultati a 30, 60 e 144 FPS verificati |
| Input GLFW | WASD simultanei/opposti, pressioni SPACE/E, mantenimento, ripetizione e recupero focus verificati |
| Proiettili, collisioni e spiriti | Direzione, punta del bastone, cooldown, contatto continuo, danni e riapparizione verificati |
| Hermite e triangolazione | Basi, tangenti, chiusura C1, contorni concavi e area verificati |
| Fiamme e pentacolo | Sei colori rilevati dal framebuffer e attivazione dei cinque vertici verificati |
| Partita completa | Raccolta, ritorno, E, vittoria, sconfitta e blocco dei comandi verificati |
| HUD | Rendering e controllo visivo a 1280x720, 640x360, 600x900 e 1600x600 |
| Ridimensionamento e minimizzazione | Ripristino e chiusura della finestra Release verificati |
| Bloom HDR | Attachment RGBA16F, luce diffusa oltre la sagoma e ripristino dello stato OpenGL verificati |
| Framebuffer degli effetti | Dimensioni normali, dispari e 1x1 verificate |
| Dissolvenza degli spiriti | Posa ferma, collisioni subito disattivate e scomparsa temporizzata verificate |
| Pentacolo e onda | Uniform temporali/progresso, avvio dopo vittoria e conclusione senza ripetizione verificati |
| Vignettatura | Aumento del rosso ai bordi con centro e HUD leggibili verificato |

Le prove grafiche hanno utilizzato il driver OpenGL reale, senza errori
OpenGL rilevati; messaggi e cambi di stato riutilizzano le istanze della scena.
Visual Studio 2022/v143 resta una configurazione supportata dal progetto,
ma non e stata eseguita su questa macchina. Su altri driver e opportuno
ripetere le prove di avvio e ridimensionamento.

- **Toolchain non trovata**: aprire Visual Studio Installer, scegliere
  Modifica e installare il carico di lavoro desktop C++ con Windows SDK.
- **Windows SDK non trovato**: installare un SDK completo dall'Installer.
- **MSB8003, ARSDK001/ARSDK002 o C1083 su `math.h`/`assert.h`**:
  mancano il Windows SDK o i suoi header/librerie Universal CRT, oppure la
  versione selezionata non e disponibile. Per correggere:
  1. Aprire **Visual Studio Installer**, individuare Visual Studio e premere
     **Modifica**.
  2. In **Componenti singoli**, cercare **Windows SDK** e selezionare un
     **Windows 11 SDK** o **Windows 10 SDK** completo. Il Windows 11 SDK e
     utilizzabile anche per questo progetto Windows 10; installare soltanto
     MSVC o il Visual C++ Redistributable non fornisce gli header necessari.
  3. Premere **Modifica/Installa** e attendere il completamento. Se il componente
     risulta gia installato, ripristinarlo tramite l'Installer.
  4. Riaprire Visual Studio e il terminale. Nelle proprieta del progetto,
     **Generale > Versione di Windows SDK**, mantenere **10.0 (ultima versione
     installata)** oppure selezionare la versione completa appena installata.
  5. Rieseguire `avvia.cmd` o ricompilare la soluzione in x64.
  La build verifica il prerequisito prima della compilazione sia dall'IDE sia
  dallo script. I percorsi SDK sono individuati da MSBuild, senza percorsi
  assoluti nel progetto.
- **Creazione del contesto fallita**: verificare il supporto OpenGL 3.3 del
  driver; la console mostra anche il dettaglio restituito da GLFW.
- **DLL GLFW mancante**: ricompilare il progetto e mantenere `glfw3.dll`
  accanto all'eseguibile.
- **Shader non trovato**: ricompilare, verificare la sottocartella `shaders/`
  nell'output e avviare dalla directory dell'eseguibile.
- **Compilazione/link GLSL falliti**: leggere in console il file coinvolto
  e il log restituito dal driver.

Per verificare questa versione: compilare entrambe le configurazioni x64,
provare F5, Ctrl+F5 e `avvia.cmd`, ridimensionare e minimizzare la finestra,
quindi controllare la chiusura tramite ESC e pulsante della finestra. Il mago
deve muoversi con WASD e in diagonale alla stessa velocita, restare fermo con
tasti opposti e arrestarsi ai quattro bordi dell'arena. Al rilascio dei tasti
deve fermarsi; dopo minimizzazione e ripristino non deve saltare di posizione.
Testa e gemma devono rimanere circolari anche con finestra quadrata o verticale.
Provare SPACE prima del primo movimento, da fermo dopo ogni direzione e durante
un movimento diagonale. Ogni pressione deve produrre al massimo uno sparo;
mantenendo il tasto premuto non devono apparire altri proiettili. Verificare
cooldown, scomparsa ai bordi e raccolta di tutte le rune: il contatore deve
raggiungere 5/5 senza incrementi ripetuti passando sui punti gia visitati.
Controllare che i quattro spiriti si muovano con sagoma continua e bordo
inferiore concavo riempito correttamente. Un colpo deve consumare il proiettile
e nascondere un solo spirito; dopo almeno cinque secondi questo puo riapparire
a distanza sicura. Il contatto deve togliere una vita per volta, con lampeggio
e intervallo di invulnerabilita. A zero vite devono comparire SCONFITTA nel
titolo e il blocco di movimento e sparo; ESC deve continuare a funzionare.
Controllare che le cinque fiamme oscillino senza staccarsi dagli stoppini e
passino per tutti i sei colori, mentre ogni runa accende un solo vertice.
Premere E con meno di cinque rune o lontano dal centro non deve completare
il rituale. Con cinque rune, tornare al centro tenendo E premuto non deve
vincere: rilasciare e premere nuovamente E. Devono comparire VITTORIA nel
titolo e il blocco di movimento e sparo. Pentacolo e aloni devono restare
sotto i personaggi, anche al ridimensionamento.
Lo sfondo deve coprire l'intera area di disegno, avere bordi scuri e un alone
centrale viola che varia lentamente nel tempo. I colori delle parti del mago
devono restare costanti.

Controllare inoltre l'HUD: i contatori devono corrispondere a rune e vite
effettive, la barra deve ricaricarsi dopo ogni sparo e le notifiche devono
sparire dopo un breve intervallo. I pannelli VITTORIA e SCONFITTA devono
apparire dentro la finestra. Ridimensionare in formato verticale e panoramico:
testi e indicatori devono restare all'interno del viewport senza deformarsi.

Per gli effetti aggiuntivi, controllare che il bagliore si estenda intorno
alle forme luminose lasciando nitidi i testi. Colpire uno spirito: il corpo
deve dissolversi sul posto e smettere immediatamente di infliggere danni.
Ogni runa deve aumentare l'energia del pentacolo. La vittoria deve generare
una sola onda circolare, visibile dietro al pannello finale. Il danno deve
tingere gradualmente i bordi di rosso e svanire in mezzo secondo.

L'errore MSBuild `MSB4019` relativo a `Microsoft.Cpp.Default.props` indica
che mancano i target C++ di Visual Studio: aggiungere i componenti sopra
indicati tramite Visual Studio Installer.
