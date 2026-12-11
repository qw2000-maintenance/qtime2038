# QTime2038 – correctif des dates pour Quicken 2000

*[English version below](#english)*

QTime2038 permet de continuer à utiliser **Quicken 2000 (version française R77)** au-delà des échéances de dates intégrées au logiciel : 2026, 2028 et 2038.

> **Projet personnel.** QTime2038 est un travail réalisé à titre personnel, sur mon temps libre et avec mes propres moyens. Il n'a aucun lien avec mon employeur, qui ne l'a ni demandé, ni financé, ni validé.
>
> **Projet indépendant.** QTime2038 n'a aucun lien avec Quicken Inc. ni avec Intuit. Quicken est une marque de son propriétaire.
>
> **Sans garantie.** Ce correctif est fourni tel quel. Sauvegardez vos données avant de l'installer.

## Ce que le correctif corrige

| Problème sans le correctif | Avec le correctif |
|---|---|
| Quicken plante au démarrage à partir du 19/01/2038 | Démarre jusqu'au 07/02/2106 |
| Les rapports et graphiques sont vides à partir de 2028 | Corrects jusqu'au 31/12/2097 |
| Les prévisions affichent « Erreur lors de la création du rapport » depuis le 01/01/2026 | Prévisions jusqu'en novembre 2097 |
| Les raccourcis **E** et **+** des champs de date sont bloqués à décembre 2026 | Fonctionnent jusqu'en 2097 |

Le correctif agit uniquement **en mémoire**, pendant que Quicken est ouvert. Il ne modifie ni les programmes de Quicken sur le disque (à part le renommage d'un fichier), ni vos fichiers de données.

## Prérequis

- Quicken 2000 français **R77**.
- Windows 7, 8, 10 ou 11, en 32 ou 64 bits (Windows XP et Vista ne sont pas pris en charge).
- Un compte Windows avec les droits d'administrateur.

## Téléchargement et vérification

Téléchargez `QVERSION.dll` depuis la page [Releases](https://github.com/qw2000-maintenance/qtime2038/releases).

Avant de l'installer, vérifiez son empreinte SHA-256. Dans le dossier du fichier téléchargé, cliquez dans la barre d'adresse de l'Explorateur, tapez `powershell` et appuyez sur Entrée, puis tapez :

```
Get-FileHash QVERSION.dll
```

La valeur affichée doit être exactement :

```
4E6EFC13C41F256E41BF1B6C135681A6689970BFC2787971C5BD28063B922B18
```

Si elle est différente, **n'installez pas le fichier**.

## Installation

1. Dans Quicken, sauvegardez votre fichier de données (*Fichier > Sauvegarder*), puis fermez Quicken.
2. Ouvrez le dossier de Quicken : `C:\Program Files (x86)\Quickenw` (Windows 64 bits) ou `C:\Program Files\Quickenw` (Windows 32 bits).
3. Copiez le fichier `QVERSION.dll` d'origine dans un endroit sûr.
4. Dans le dossier de Quicken, renommez `QVERSION.dll` en `QVERSION_ORIG.dll` (exactement ce nom).
5. Copiez le `QVERSION.dll` du correctif dans le dossier de Quicken. Acceptez la demande d'autorisation de Windows.

Certains antivirus peuvent bloquer le correctif, qui n'est pas signé numériquement. Ne créez une exception que si l'empreinte SHA-256 est correcte.

## Vérification

Lancez Quicken, puis tapez `%TEMP%` dans la barre d'adresse de l'Explorateur et ouvrez `QTime2038.log` avec le Bloc-notes. La dernière ligne doit contenir « QTime2038 actif » et la mention « oui » quatre fois.

## Retrait du correctif

Quicken fermé : supprimez le `QVERSION.dll` du correctif, puis renommez `QVERSION_ORIG.dll` en `QVERSION.dll`.

## Limites

- Rapports, graphiques, rappels et prévisions : de **1970 à 2097**. Les dates antérieures à 1970 sont lues 128 ans plus tard.
- Les années 2070 à 2097 s'affichent avec une apostrophe (`01/01'70`), sans effet sur le fonctionnement.
- Date du jour : jusqu'au **07/02/2106**.
- Les services bancaires en ligne d'origine, arrêtés depuis longtemps, ne sont pas rétablis.

La documentation technique détaille le fonctionnement, les essais et les limites.

## Contenu du dépôt

| Fichier | Contenu |
|---|---|
| `qtime2038_v5.c` | Code source (commentaires en français) – c'est de lui qu'est compilée la DLL publiée |
| `qtime2038_v5_en.c` | Même code, commentaires traduits en anglais |
| `QTime2038_Documentation.pdf` | Documentation technique (français) |
| `QTime2038_Documentation_EN.pdf` | Traduction anglaise (le français fait foi) |
| `SHA256.txt` | Empreinte de la DLL publiée |
| `LICENSE.txt` | Texte de la licence Apache 2.0 |

## Licence et origine

Copyright 2026 Jérôme Quévremont. Code et documentation sous **licence Apache 2.0** (voir `LICENSE.txt`).

Le code et la documentation ont été générés par Claude Opus 5.5 (Anthropic), à partir des instructions et des tests de Jérôme Quévremont.

---

<a id="english"></a>

# QTime2038 – date fix for Quicken 2000

QTime2038 keeps **Quicken 2000 (French version R77)** working beyond the date limits built into the software: 2026, 2028 and 2038.

> **Personal project.** QTime2038 is a personal project, developed in my own time and with my own resources. It is not affiliated with my employer, which did not request, fund or endorse it.
>
> **Independent project.** QTime2038 is not affiliated with Quicken Inc. or Intuit. Quicken is a trademark of its owner.
>
> **No warranty.** This fix is provided as is. Back up your data before installing it.

## What it fixes

| Without the fix | With the fix |
|---|---|
| Quicken crashes at startup from 19 January 2038 | Starts until 7 February 2106 |
| Reports and graphs are empty from 2028 | Correct until 31 December 2097 |
| Forecasts show an error (« Erreur lors de la création du rapport ») since 1 January 2026 | Forecasts until November 2097 |
| The **E** and **+** date-field shortcuts stop at December 2026 | Work until 2097 |

The fix works **in memory only**, while Quicken is running. It does not change Quicken's program files on disk (apart from renaming one file) or your data files.

## Requirements

- Quicken 2000, French version **R77**.
- Windows 7, 8, 10 or 11, 32 or 64 bits (Windows XP and Vista are not supported).
- A Windows account with administrator rights.

## Download and check

Download `QVERSION.dll` from the [Releases](https://github.com/qw2000-maintenance/qtime2038/releases) page and check its SHA-256 hash with `Get-FileHash QVERSION.dll` in PowerShell. It must be exactly:

```
4E6EFC13C41F256E41BF1B6C135681A6689970BFC2787971C5BD28063B922B18
```

If it differs, **do not install the file**.

## Installation

1. In Quicken, back up your data file, then close Quicken.
2. Open the Quicken folder: `C:\Program Files (x86)\Quickenw` (64-bit Windows) or `C:\Program Files\Quickenw` (32-bit Windows).
3. Copy the original `QVERSION.dll` to a safe place.
4. In the Quicken folder, rename `QVERSION.dll` to `QVERSION_ORIG.dll` (exactly this name).
5. Copy the fix's `QVERSION.dll` into the Quicken folder and accept Windows' permission request.

The fix is not digitally signed, so some antivirus programs may block it. Only add an exception if the SHA-256 hash is correct.

## Check

Start Quicken, type `%TEMP%` in the File Explorer address bar and open `QTime2038.log` in Notepad. The last line must contain « QTime2038 actif » (“QTime2038 active”) and « oui » (“yes”) four times.

## Removal

With Quicken closed, delete the fix's `QVERSION.dll`, then rename `QVERSION_ORIG.dll` back to `QVERSION.dll`.

## Limits

- Reports, graphs, reminders and forecasts: **1970 to 2097**. Dates before 1970 are read 128 years later.
- Years 2070 to 2097 are displayed with an apostrophe (`01/01'70`); this does not affect operation.
- Current date: until **7 February 2106**.
- The original online banking services, discontinued long ago, are not restored.

See the technical documentation for details on how the fix works, the tests and the limits.

## License and origin

Copyright 2026 Jérôme Quévremont. Code and documentation under the **Apache License 2.0** (see `LICENSE.txt`).

The code and documentation were generated by Claude Opus 5.5 (Anthropic), based on Jérôme Quévremont's instructions and tests.
