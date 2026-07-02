# Bowling Physics Guide

Questa guida spiega la base C++ aggiunta al progetto per costruire un bowling stile Wii Sports giocabile da mouse e tastiera.

## Obiettivo

Il gameplay deve essere deciso dalla fisica: dopo il rilascio, la palla non viene spostata a mano. Il Pawn legge il gesto del giocatore, calcola potenza ed effetto, poi la palla usa componenti fisiche Chaos con `AddImpulse` e `AddAngularImpulseInRadians`.

## Comandi

- `A` / `D`: modificano la posizione laterale sulla lane.
- `R`: alterna tra spostamento laterale e rotazione del tiro.
- `M1`: tieni premuto, trascina il mouse in avanti, rilascia per tirare.
- `Mouse X` durante il drag: crea effetto verso sinistra/destra.
- `Spazio`: reset della palla, mantenendo posizione e direzione attuali.
- `P`: reset dei birilli e riavvio del frame corrente.

## Uso in editor

Le classi C++ principali sono `Blueprintable` e possono essere usate dal pannello `Place Actors` / `C++ Classes`.

Il flusso consigliato e:

1. trascina `BowlingAlley` nel livello;
2. spostala e ruotala dove vuoi;
3. lascia attivo `bIsGameplayAlley` sulla lane che vuoi usare per la partita;
4. premi Play.

Se nel livello esiste una `BowlingAlley`, il `GameMode` usa quella e non ne crea una nuova. La lane mostra anche 10 preview dei birilli in editor; a Play vengono spawnati i birilli fisici veri nelle stesse posizioni.

Puoi anche piazzare un `BowlingPlayerPawn`: il `GameMode` lo possiede invece di spawnarne uno nuovo. Di default il Pawn si allinea alla `BowlingAlley` principale; se vuoi usare posizione e rotazione del Pawn impostate manualmente in editor, disattiva `bAlignToGameplayAlley`.

Se piazzi una `BowlingBall`, il Pawn la riusa invece di spawnarne una nuova.

## Classi principali

### `ABowlingGameModeBase`

Imposta il Pawn e l'HUD di default. In `BeginPlay` controlla se esiste gia una lane; se non la trova, genera `ABowlingAlley` sopra l'origine mondo usando `fPlayfieldZ`. Questo permette di premere Play anche nella mappa blank/open world senza nascondere la pista sotto terreno o acqua.

### `ABowlingAlley`

Costruisce la corsia con mesh base di Unreal e genera i 10 birilli in formazione triangolare.

I pezzi della lane sono mesh statiche con collisione `BlockAll`. I birilli sono actor separati, cosi Chaos puo simulare ogni corpo in modo indipendente.

`SweepKnockedPins` rimuove dal gioco i birilli caduti dopo il primo tiro del frame. Non li distrugge: li nasconde, disattiva collisione/fisica e li conserva per il prossimo `ResetPins`. Questo serve per dare al giocatore un secondo tiro pulito per tentare lo spare.

### `ABowlingPin`

Usa `PinVisual` come corpo fisico principale. Questo significa che la mesh visibile del birillo e anche il corpo che Chaos simula.

Per far funzionare bene questa scelta, la Static Mesh del birillo deve avere collisione semplice/convessa: in Unreal apri la mesh del birillo e usa `Collision > Auto Convex Collision`, oppure importa collisioni UCX dal DCC. Evita `Use Complex Collision As Simple` per i birilli dinamici: e una collisione a triangoli pensata per casi statici o query, non per un rigid body fisico stabile.

I birilli vengono messi a riposo dopo spawn/reset con `PutRigidBodyToSleep`. Questo e voluto: un birillo vero sta fermo finche non viene urtato. Chaos lo sveglia automaticamente quando la palla lo colpisce. `fCenterOfMassZOffset` abbassa leggermente il centro di massa per compensare collisioni convex non perfettamente piatte e rendere il birillo piu stabile.

Quando la lane genera o ripristina i birilli usa `ResetPinOnSurface`: prima piazza il birillo sulla quota della lane, poi legge il bound inferiore della mesh e corregge la Z in modo che la base parta gia appoggiata alla superficie. Questo evita la caduta iniziale dall'alto e funziona sia con mesh che hanno il pivot al centro sia con mesh che hanno il pivot vicino alla base.

`IsKnockedDown` considera abbattuto un birillo se e inclinato abbastanza o se si e spostato dalla posizione iniziale.

### `ABowlingPlayerPawn`

Gestisce input, mira, drag del mouse e feedback HUD.

La cosa importante e che salva due valori persistenti:

- `fLaneOffset`: posizione laterale della palla.
- `fAimYawDegrees`: rotazione del tiro.

Questi valori non vengono azzerati dopo il lancio. La guida visiva della mira viene nascosta mentre la palla e in corsa, ma al tiro successivo ricompare usando gli stessi valori salvati.

Il Pawn viene portato alla stessa quota della lane con `fPlayfieldZ`, cosi camera, palla e pista partono allineate anche usando mappe template.

Il Pawn gestisce anche il flusso base dei frame:

1. tiro 1;
2. se cadono tutti i birilli, e strike e il frame si chiude;
3. se non cadono tutti, i birilli caduti vengono spazzati via e il giocatore fa il tiro 2;
4. se dopo il tiro 2 il totale del frame arriva a 10, e spare;
5. dopo il tiro 2, o dopo uno strike, si passa al frame successivo;
6. dopo `iFramesPerSet` frame si passa al set successivo.

Il punteggio attuale e un conteggio base dei birilli caduti nel set. Non applica ancora i bonus ufficiali di strike/spare.

Dopo il tiro, il sistema controlla quanto avanti e arrivata la palla nello spazio locale della lane. Il frame viene risolto solo se la palla ha raggiunto almeno `fMinimumThrowResolveX`, oppure se ha superato il fondo della corsia con `fBallOutOfPlayX`. Se la palla si ferma prima della zona birilli, il tiro viene considerato corto: la palla torna in posizione e il giocatore riprova lo stesso tiro senza modificare frame, punteggio o birilli.

`fMaxThrowResolveTime` resta un fallback per chiudere un tiro che ha gia raggiunto la zona utile ma continua a rotolare o ruotare lentamente. `fMaxIncompleteThrowTime`, invece, evita che un tiro troppo lento resti bloccato all'infinito prima dei birilli.

Durante il drag, il Pawn raccoglie campioni del mouse negli ultimi `fReleaseSampleWindow` secondi. Al rilascio:

1. separa il movimento verticale in avanti da quello all'indietro usando `fMouseForwardSign`;
2. se il gesto dominante e all'indietro, mostra un errore e non lancia la palla;
3. se la velocita in avanti e sotto `fMinimumReleaseSpeed`, mostra il messaggio "Spinta troppo lenta";
4. confronta media e picco recente della velocita in avanti, per rendere valido anche un gesto breve ma deciso;
5. se e valida, mappa la velocita in una potenza normalizzata `0..1`;
6. la potenza viene clampata tra `fMinimumReleaseSpeed` e `fMaximumReleaseSpeed`;
7. calcola lo spin da velocita e distanza laterale del mouse;
8. passa direzione, potenza ed effetto alla palla.

### `ABowlingBall`

La palla ha una mesh sferica con `Simulate Physics` attivato solo al lancio.

Al lancio applica:

- impulso lineare nella direzione scelta;
- impulso angolare di rotolamento sull'asse laterale;
- impulso angolare di effetto sull'asse di avanzamento;
- un piccolo impulso laterale temporaneo che simula l'hook generato dalla rotazione e dall'attrito con la lane.

Quest'ultimo impulso usa comunque Chaos (`AddImpulse`) e viene scalato con `DeltaSeconds`: il corpo resta fisico, non viene teletrasportato e non viene guidato cinematicamente, ma l'effetto non cambia drasticamente quando cambiano gli FPS.

## Stabilita fisica e FPS

Il progetto abilita il substepping di Chaos in `DefaultEngine.ini`:

- `MaxPhysicsDeltaTime=0.100000`;
- `bSubstepping=True`;
- `MaxSubstepDeltaTime=0.008333`;
- `MaxSubsteps=12`.

Questo serve per evitare che, durante i cali iniziali di FPS del Play In Editor, la fisica venga simulata con un delta troppo grande o troppo clampato. Se la palla viene lanciata mentre l'editor gira a pochi FPS, Chaos puo spezzare quel frame lento in piu step fisici e mantenere una velocita piu coerente.

Questa impostazione viene letta all'avvio dell'editor: dopo aver modificato `DefaultEngine.ini`, chiudi e riapri Unreal per essere sicuro che la nuova configurazione sia attiva.

## Parametri da bilanciare in editor

Nel Pawn:

- `fMinimumReleaseSpeed`: sotto questa soglia il tiro fallisce.
- `fMaximumReleaseSpeed`: sopra questa soglia la potenza resta al massimo.
- `fPeakReleaseSpeedWeight`: quanto conta il picco recente del movimento rispetto alla media del gesto.
- `fMouseSpeedForMaxSpin`: velocita laterale necessaria per effetto massimo.
- `fMouseDistanceForMaxSpin`: distanza laterale accumulata per effetto massimo.
- `fMouseForwardSign`: segno usato per definire quale direzione verticale del mouse vale come gesto in avanti.
- `fMaxLaneOffset`: limite sinistra/destra.
- `fMaxAimYawDegrees`: limite rotazione del tiro.
- `fBallStartZ`: altezza iniziale del centro della palla sopra la lane.
- `fAutoResetDelay`: attesa breve dopo palla ferma o fuori pista prima di risolvere il tiro.
- `fShortThrowResetDelay`: attesa breve prima di ripristinare un tiro che si e fermato prima dei birilli.
- `fMinimumThrowResolveX`: X locale minima che la palla deve raggiungere per essere conteggiata come tiro valido sul frame.
- `fMaxThrowResolveTime`: tempo massimo dopo cui il tiro viene risolto comunque.
- `fMaxIncompleteThrowTime`: tempo massimo dopo cui un tiro che non ha raggiunto la zona birilli viene annullato e fatto riprovare.
- `iFramesPerSet`: numero di frame prima del set successivo.

Nella Alley:

- `fPinSurfaceZ`: quota locale della superficie su cui devono appoggiarsi i birilli. Sulla lane generata in C++ il valore corretto e `0`.
- `fPinSpacing`: distanza tra i birilli.

Nella Ball:

- `fMinLaunchImpulse`: impulso minimo del tiro valido.
- `fMaxLaunchImpulse`: impulso massimo, cioe il clamp della potenza fisica.
- `fMaxSpinAngularImpulse`: quanto spin iniziale puo ricevere la palla.
- `fHookForcePerSpeed`: quanto lo spin curva la traiettoria.
- `fMaxHookForce`: clamp della forza laterale.

`fMinimumReleaseSpeed` e `fMinLaunchImpulse` lavorano insieme ma non sono la stessa cosa: il primo decide se il gesto del mouse e valido, il secondo decide quanta energia fisica riceve il tiro piu debole accettato. Per questo `fMinLaunchImpulse` deve essere abbastanza alto da far arrivare la palla ai birilli in condizioni normali.

## Nota sui nomi

Il codice usa prefissi leggibili per i valori principali (`f` per float, `i` per int, `v` per vector, `r` per rotator, `s` per string). Per i booleani ho mantenuto `b`, che e lo standard Unreal piu riconoscibile nei sistemi riflessi da UHT e nell'editor.
