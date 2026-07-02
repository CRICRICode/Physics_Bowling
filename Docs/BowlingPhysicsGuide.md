# Bowling Physics Guide

Questa guida spiega la base C++ aggiunta al progetto per costruire un bowling stile Wii Sports giocabile da mouse e tastiera.

## Obiettivo

Il gameplay deve essere deciso dalla fisica: dopo il rilascio, la palla non viene spostata a mano. Il Pawn legge il gesto del giocatore, calcola potenza ed effetto, poi la palla usa componenti fisiche Chaos con `AddImpulse`, `AddAngularImpulseInRadians` e `AddForce`.

## Comandi

- `A` / `D`: modificano la posizione laterale sulla lane.
- `R`: alterna tra spostamento laterale e rotazione del tiro.
- `M1`: tieni premuto, trascina il mouse in avanti, rilascia per tirare.
- `Mouse X` durante il drag: crea effetto verso sinistra/destra.
- `Spazio`: reset della palla, mantenendo posizione e direzione attuali.
- `P`: reset dei birilli e riavvio del frame corrente.

## Classi principali

### `ABowlingGameModeBase`

Imposta il Pawn e l'HUD di default. In `BeginPlay` controlla se esiste gia una lane; se non la trova, genera `ABowlingAlley` sopra l'origine mondo usando `fPlayfieldZ`. Questo permette di premere Play anche nella mappa blank/open world senza nascondere la pista sotto terreno o acqua.

### `ABowlingAlley`

Costruisce la corsia con mesh base di Unreal e genera i 10 birilli in formazione triangolare.

I pezzi della lane sono mesh statiche con collisione `BlockAll`. I birilli sono actor separati, cosi Chaos puo simulare ogni corpo in modo indipendente.

`SweepKnockedPins` rimuove dal gioco i birilli caduti dopo il primo tiro del frame. Non li distrugge: li nasconde, disattiva collisione/fisica e li conserva per il prossimo `ResetPins`. Questo serve per dare al giocatore un secondo tiro pulito per tentare lo spare.

### `ABowlingPin`

Usa una `UCapsuleComponent` come corpo fisico principale e un cilindro come visual. La capsula e leggera, stabile e adatta al contatto con la palla. `IsKnockedDown` considera abbattuto un birillo se e inclinato abbastanza o se si e spostato dalla posizione iniziale.

### `ABowlingPlayerPawn`

Gestisce input, mira, drag del mouse e feedback HUD.

La cosa importante e che salva due valori persistenti:

- `fLaneOffset`: posizione laterale della palla.
- `fAimYawDegrees`: rotazione del tiro.

Questi valori non vengono azzerati dopo il lancio. Per questo la direzione rimane visibile e invariata come richiesto.

Il Pawn viene portato alla stessa quota della lane con `fPlayfieldZ`, cosi camera, palla e pista partono allineate anche usando mappe template.

Il Pawn gestisce anche il flusso base dei frame:

1. tiro 1;
2. se cadono tutti i birilli, e strike e il frame si chiude;
3. se non cadono tutti, i birilli caduti vengono spazzati via e il giocatore fa il tiro 2;
4. se dopo il tiro 2 il totale del frame arriva a 10, e spare;
5. dopo il tiro 2, o dopo uno strike, si passa al frame successivo;
6. dopo `iFramesPerSet` frame si passa al set successivo.

Il punteggio attuale e un conteggio base dei birilli caduti nel set. Non applica ancora i bonus ufficiali di strike/spare.

Dopo il tiro, il sistema aspetta che la palla si fermi o superi il fondo della lane per un breve tempo. Se questo non accade, `fMaxThrowResolveTime` chiude comunque il tiro: cosi il frame non rimane bloccato se la palla continua a rotolare o ruotare lentamente.

Durante il drag, il Pawn raccoglie campioni del mouse negli ultimi `fReleaseSampleWindow` secondi. Al rilascio:

1. calcola la velocita verticale recente usando la distanza assoluta su Y, cosi il tiro non dipende dal segno con cui il sistema operativo/Unreal interpreta il movimento del mouse;
2. se e sotto `fMinimumReleaseSpeed`, mostra il messaggio "Rilascio troppo debole";
3. confronta media e picco recente della velocita, per rendere valido anche un gesto breve ma deciso;
4. se e valida, mappa la velocita in una potenza normalizzata `0..1`;
5. la potenza viene clampata tra `fMinimumReleaseSpeed` e `fMaximumReleaseSpeed`;
6. calcola lo spin da velocita e distanza laterale del mouse;
7. passa direzione, potenza ed effetto alla palla.

### `ABowlingBall`

La palla ha una mesh sferica con `Simulate Physics` attivato solo al lancio.

Al lancio applica:

- impulso lineare nella direzione scelta;
- impulso angolare di rotolamento sull'asse laterale;
- impulso angolare di effetto sull'asse di avanzamento;
- una piccola forza laterale temporanea che simula l'hook generato dalla rotazione e dall'attrito con la lane.

Questa ultima forza usa comunque Chaos (`AddForce`), quindi il corpo resta fisico: non viene teletrasportato e non viene guidato cinematicamente.

## Parametri da bilanciare in editor

Nel Pawn:

- `fMinimumReleaseSpeed`: sotto questa soglia il tiro fallisce.
- `fMaximumReleaseSpeed`: sopra questa soglia la potenza resta al massimo.
- `fPeakReleaseSpeedWeight`: quanto conta il picco recente del movimento rispetto alla media del gesto.
- `fMouseSpeedForMaxSpin`: velocita laterale necessaria per effetto massimo.
- `fMouseDistanceForMaxSpin`: distanza laterale accumulata per effetto massimo.
- `fMaxLaneOffset`: limite sinistra/destra.
- `fMaxAimYawDegrees`: limite rotazione del tiro.
- `fBallStartZ`: altezza iniziale del centro della palla sopra la lane.
- `fAutoResetDelay`: attesa breve dopo palla ferma o fuori pista prima di risolvere il tiro.
- `fMaxThrowResolveTime`: tempo massimo dopo cui il tiro viene risolto comunque.
- `iFramesPerSet`: numero di frame prima del set successivo.

Nella Ball:

- `fMinLaunchImpulse`: impulso minimo del tiro valido.
- `fMaxLaunchImpulse`: impulso massimo, cioe il clamp della potenza fisica.
- `fMaxSpinAngularImpulse`: quanto spin iniziale puo ricevere la palla.
- `fHookForcePerSpeed`: quanto lo spin curva la traiettoria.
- `fMaxHookForce`: clamp della forza laterale.

## Nota sui nomi

Il codice usa prefissi leggibili per i valori principali (`f` per float, `i` per int, `v` per vector, `r` per rotator, `s` per string). Per i booleani ho mantenuto `b`, che e lo standard Unreal piu riconoscibile nei sistemi riflessi da UHT e nell'editor.
