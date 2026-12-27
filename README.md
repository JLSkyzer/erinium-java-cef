# MCEF java-cef

Modified version of java-cef for use with MCEF

Fork d'[Erinium](https://github.com/JLSkyzer) du java-cef de [CinemaMod](https://github.com/CinemaMod/java-cef), branche
`erinium/2.1.6` : le pont entre Java et Chromium (CEF 116), avec la cadence des pages réglable.

## Où le récupérer

**Rien à installer à la main, et aucune dépendance Gradle vers ce dépôt.**

| Vous êtes | Ce qu'il vous faut |
|---|---|
| Joueur | Le jar de [erinium-mcef](https://github.com/JLSkyzer/erinium-mcef/releases) dans `mods`. Au premier lancement, il télécharge les natifs d'ici. |
| Développeur d'un mod | Dépendre de `fr.eriniumgroup:erinium_mcef` : bloc Gradle dans le [README d'erinium-mcef](https://github.com/JLSkyzer/erinium-mcef#d%C3%A9pendre-de-la-biblioth%C3%A8que-depuis-un-mod-forge-1201). Les classes `org.cef` sont dans ce jar. |

Les **natifs** (Chromium et la bibliothèque compilée) sont dans les [Releases](../../releases) de ce dépôt, une par commit
compilé : tag `natifs-<hash du commit>`, une archive `<plateforme>.tar.gz` et son `.sha256` par plateforme (Windows, Linux,
macOS ; amd64 et arm64). Ils dépassent 100 Mo, d'où les Releases GitHub et non un dépôt Maven.

## Publier de nouveaux natifs

Après un commit qui change le code : pousser un tag `natifs-<hash du commit>` (ou lancer à la main le workflow
« Natifs Erinium »), puis, dans erinium-mcef, `tools\Synchroniser-JavaCef.ps1`.
