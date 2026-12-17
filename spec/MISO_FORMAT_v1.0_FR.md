# MISO — MP3 ISO — Format ouvert d'image de disque audio — Spécification v1.0

Statut : **brouillon en vue du gel de la v1.0** · Texte de référence en anglais : [MISO_FORMAT_v1.0.md](MISO_FORMAT_v1.0.md) (le texte anglais fait foi) · Licence de ce document : **CC0 1.0** (dédié au domaine public)

Les mots DOIT, NE DOIT PAS, DEVRAIT, NE DEVRAIT PAS et PEUT s'interprètent comme MUST, MUST NOT, SHOULD, SHOULD NOT et MAY dans la RFC 2119.

MISO est le pendant MP3 de FISO. Il reprend sans changement le conteneur, la structure du disque, les métadonnées et les images de FISO ; ce document ne décrit que les différences. Il se lit avec la [spécification FISO](FISO_FORMAT_v1.0_FR.md), appelée ci-dessous **[FISO]**.

---

## 1. Objet et périmètre

Une image MISO (`.miso`, type MIME `application/x-miso-image`) contient **un disque audio** (ou une suite audio équivalente construite à partir de fichiers) dans un seul fichier, comme une image FISO, avec l'audio compressé en **MP3** (MPEG-1, MPEG-2 ou MPEG-2.5 Audio Layer III) :

* tout le programme audio, en flux MP3 sans blanc, un par piste ;
* la structure du disque (pistes, index, pré-gaps, audio caché avant la piste 1, ISRC, MCN, drapeaux et, pour un disque, la table des matières d'origine) ;
* les métadonnées descriptives, y compris l'appartenance à un album de plusieurs disques ;
* les images intégrées ;
* des empreintes d'intégrité (SHA-256 de chaque bloc, de chaque flux MP3 et de toute la suite audio).

Le MP3 est un format avec perte. Une image MISO sert à l'écoute et aux bibliothèques portables ; l'archive sans perte d'un disque est une image FISO. Convertir une image FISO en MISO est une opération normale (§8) ; l'inverse ne l'est pas (§8.2).

**Nom.** « MISO » signifie *MP3 ISO* : un fichier qui contient tout un disque, comme une image ISO, avec l'audio en MP3. Une image MISO n'est pas un système de fichiers ISO 9660.

## 2. Conventions

Comme dans [FISO] §2. Dans ce document, les *échantillons décodés* sont ceux qu'un décodeur produit pour un flux, comptés depuis le premier échantillon de la première trame audio, et le **retard du décodeur** désigne les 529 échantillons de latence du banc de filtres de synthèse de l'ISO/CEI 11172-3, que tout décodeur conforme produit avant le premier échantillon encodé.

## 3. Organisation du fichier

Identique à [FISO] §3, avec ces différences :

| Élément | FISO | MISO |
|---|---|---|
| `magic` (en-tête, position 0) | `89 46 49 53 4F 0D 0A 0A` (`\x89FISO\r\n\n`) | `89 4D 49 53 4F 0D 0A 0A` (`\x89MISO\r\n\n`) |
| `version_major` / `version_minor` | 1 / 0 | 1 / 0 (les versions de MISO sont indépendantes de celles de FISO) |
| Type des blocs audio | `FLAC` | `MPEG` (critique, ≥ 1) |

Une image MISO NE DOIT PAS contenir de bloc `FLAC` et une image FISO NE DOIT PAS contenir de bloc `MPEG` ; chacun est un bloc critique inconnu pour l'autre format. Les autres types de blocs (`LAYT`, `META`, `PICT`, `CDTX`, `RLOG`) sont ceux de [FISO] §3.4, avec les mêmes règles.

## 4. Audio : segments et suite audio

### 4.1 Suite audio et découpage

Comme dans [FISO] §4.1–4.2 : une suite audio continue de `total_samples` échantillons, découpée en segments à l'INDEX 01 de chaque piste (plus un segment HTOA s'il existe). Le pré-gap de la piste N+1 est rangé à la fin du segment de la piste N. Chaque segment est un bloc `MPEG`.

### 4.2 Contenu d'un bloc `MPEG`

* Un flux élémentaire MPEG audio Layer III : une **trame d'en-tête** facultative suivie des trames audio, contiguës, sans rien entre elles.
* La trame d'en-tête, si elle existe, est la première trame et c'est une trame Xing, Info ou VBRI. Elle ne contient pas d'audio et les lecteurs NE DOIVENT PAS la décoder. Les programmes qui écrivent une image DEVRAIENT écrire une trame d'en-tête LAME `Info` (débit constant) ou `Xing` (débit variable) avec le retard et le remplissage de l'encodeur, pour qu'un segment enregistré comme fichier `.mp3` se lise sans blanc dans les lecteurs courants.
* Un segment NE DOIT PAS contenir d'étiquettes : ni ID3v1, ni ID3v2, ni APE, ni Lyrics. Les métadonnées sont dans `META`/`PICT`, si bien que les modifier ne touche jamais à l'audio.
* Les débits « free format » sont interdits. Toutes les trames d'un segment, et tous les segments d'une image, DOIVENT avoir la même fréquence d'échantillonnage, le même nombre de canaux (1 ou 2) et le même nombre d'échantillons par trame.
* Le débit et le mode stéréo PEUVENT varier d'une trame à l'autre (débit variable, joint stereo).

### 4.3 Décodage d'un segment

Un enregistrement de segment (§5) donne `start_sample`, `length_samples` et `decoder_skip`. Pour obtenir les `length_samples` échantillons d'un segment, un lecteur décode les trames audio du flux (sans la trame d'en-tête) et garde les échantillons décodés `decoder_skip` … `decoder_skip + length_samples − 1`. Les échantillons décodés avant et après sont écartés.

`decoder_skip` compte le retard de l'encodeur et celui du décodeur. Pour un flux encodé par LAME avec un retard d'encodeur *D* (inscrit dans sa trame d'en-tête LAME), `decoder_skip = D + 529` ; les échantillons qui suivent la plage correspondent au remplissage de l'encodeur moins 529. Quand un flux n'a pas d'informations de lecture sans blanc (un fichier MP3 rangé tel qu'il a été reçu), `decoder_skip` vaut 0 et `length_samples` le nombre d'échantillons décodés.

Le flux décodé DOIT contenir au moins `decoder_skip + length_samples` échantillons.

### 4.4 Format des échantillons

Les décodeurs MP3 produisent ici des échantillons sur 16 bits : dans le `LAYT` d'une image MISO, `bits_per_sample` DOIT valoir 16 et `channels` 1 ou 2. La fréquence d'échantillonnage est celle du MP3 (8 kHz … 48 kHz). Un programme qui encode un audio de fréquence plus élevée DOIT le rééchantillonner (à 48 kHz pour les multiples de 48 kHz, sinon à 44,1 kHz) et recalculer en conséquence toutes les positions de la structure.

## 5. Bloc `LAYT`

Identique à [FISO] §5, avec ces différences :

* `bits_per_sample` = 16, `channels` ∈ {1, 2} (§4.4).
* Le drapeau `CDDA` NE DOIT PAS être activé : une image MISO n'est jamais gravée telle quelle sur un CD (§8.3).
* `HAS_TOC` n'est activé que pour une table des matières lue sur un disque physique (`PHYSICAL_SOURCE`), ce qui conserve l'identifiant de disque MusicBrainz du CD d'origine. Un programme NE DOIT PAS en fabriquer une.
* Enregistrement de segment, octets 56–59 (réservés dans FISO, où ils DOIVENT valoir 0) : `decoder_skip` (u32), §4.3. Les octets 60–63 restent réservés (0).
* Champ `pcm_sha256` des segments (octets 24–55) : voir §7.
* `timeline_pcm_sha256` (octets 40–71 de l'en-tête) : voir §7.

## 6. Blocs `META` et `PICT`

`META` suit [FISO] §6 et le même schéma JSON (`"schema": "fiso.meta/1"`, `spec/schemas/fiso-meta-1.schema.json`). `PICT`, `CDTX` et `RLOG` suivent [FISO] §7.

`provenance.encoding` indique comment les flux MP3 ont été produits :

```json
"encoding": { "encoder": "LAME 3.100", "mode": "cbr", "bitrate": 320, "copied_tracks": [4, 5] }
"encoding": { "encoder": "LAME 3.100", "mode": "vbr", "quality": 0 }
```

* `mode` : `cbr` (débit constant, `bitrate` en kbit/s) ou `vbr` (débit variable, `quality` de 0 = meilleure à 9) ;
* `copied_tracks` : pistes dont les trames MP3 ont été copiées telles quelles depuis des fichiers MP3 (encodées ailleurs, avec des réglages inconnus). En son absence, toutes les pistes ont été encodées par l'encodeur indiqué avec ces réglages.

Une image convertie depuis une image FISO porte `provenance.derived_from` (le nom du fichier FISO) et garde le reste de sa provenance, y compris `rip`.

## 7. Intégrité

Les décodeurs MP3 ne sont pas tenus de produire exactement les mêmes échantillons : deux décodeurs conformes peuvent différer sur les derniers bits. MISO calcule donc ses empreintes sur les données MP3 rangées, et non sur les échantillons décodés :

* le champ `pcm_sha256` d'un segment contient le SHA-256 des données de son bloc `MPEG` (la même valeur que dans la table des blocs) ;
* `timeline_pcm_sha256` contient le SHA-256 de la concaténation des empreintes de 32 octets des segments, dans l'ordre de la suite audio.

Un vérificateur conforme rend les trois états indépendants de [FISO] §8 ; **Audio intègre** signifie ici que les empreintes des segments et de la suite audio correspondent aux données rangées et que chaque trame audio se décode sans erreur, sur au moins `decoder_skip + length_samples` échantillons. **Rip vérifié** garde son sens : il indique que le disque a été contrôlé par une référence externe au moment de sa lecture, avant l'encodage.

## 8. Conversions

### 8.1 De FISO vers MISO

Un programme PEUT créer une image MISO à partir d'une image FISO : il décode la suite audio de l'image FISO, encode chaque segment, et garde la structure (recalculée en cas de rééchantillonnage, §4.4), les métadonnées, les images, `CDTX` et la provenance, en ajoutant `derived_from`. L'image FISO n'est pas modifiée.

### 8.2 De MISO vers FISO

Un programme NE DOIT PAS créer d'image FISO à partir d'une image MISO ou de fichiers MP3. FISO est une archive sans perte : une copie FLAC d'un MP3 décodé aurait l'air sans perte tout en ne contenant que ce que le MP3 a gardé. Seule exception : une version CD temporaire (§8.3), qui n'est jamais conservée comme image FISO.

### 8.3 Graver un CD

Une image MISO n'est jamais CD-DA telle quelle. Pour graver un CD, un programme décode la suite audio et fabrique une version CD comme décrit dans [FISO] §9 et dans les règles `cd_mastering` de [FISO] §6 (débuts de pistes placés sur les secteurs du CD, remplissage à la fin, et conversion de format seulement avec l'accord de l'utilisateur), puis l'exporte, en général en BIN/CUE. Le disque obtenu contient le MP3 décodé, pas l'audio du disque d'origine.

## 9. Exigences pour l'écriture et la lecture

Comme dans [FISO] §10–11. Une modification des métadonnées DOIT copier les blocs `MPEG` octet pour octet. Un lecteur DOIT valider les en-têtes de trame avant de décoder et DOIT considérer comme invalide un flux qui change de fréquence d'échantillonnage, de nombre de canaux ou de taille de trame.

## 10. Type de média et extension

Extension `.miso`. Type MIME proposé `application/x-miso-image`. Uniform Type Identifier (macOS) `fr.retrospare.miso-image`, conforme à `public.data`. Signature freedesktop.org : la chaîne `\x89MISO\r\n\n` à la position 0. Les gestionnaires de fichiers et générateurs de vignettes DEVRAIENT afficher la pochette avant comme icône d'un fichier `.miso`, comme pour FISO.

## 11. Historique

* 1.0 (brouillon) — version initiale.
