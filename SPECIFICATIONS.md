# Workout : recueil des spécifications

Application de sport pour Pebble Time 2. Version du 30 décembre 2026.

Chaque exigence a un numéro stable et un statut :

- **Demandé** : Julien l'a demandé ou approuvé.
- **À valider** : proposition qui attend l'accord de Julien.
- **Reporté** : prévu, mais pas dans la première version.

La colonne « Maquette » dit ce que le brouillon actuel montre déjà. Aucun code n'est définitif. Les écrans et le schéma d'architecture sont dans le [document à valider](https://claude.ai/artifact/JXS5Jf17gjb9NjNQKjBNzy).

## 1. Programmes

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| PRG-1 | L'application est aussi configurable que pebble-strength. | Demandé | Partiel |
| PRG-2 | On peut créer plusieurs programmes de calisthénie, de course à pied, ou mixtes. | Demandé | Oui |
| PRG-3 | Une course a une durée définie, une distance définie, ou est libre. | Demandé | Oui |
| PRG-4 | La composition d'un entraînement a son propre écran, séparé de la liste et des réglages. | Demandé | Oui |
| PRG-5 | L'ordre des éléments se change par glisser-déposer. | Demandé | Oui |
| PRG-6 | Un programme est une suite de blocs ; un bloc répète ses exercices un nombre de tours, avec un repos entre les tours. | À valider | Oui |
| PRG-7 | Un exercice a un objectif par tour (par exemple 12/10/8), un repos, un lest et un nom facultatif. Il se compte en répétitions, en durée, ou il est libre. | À valider | Oui |
| PRG-8 | La configuration se fait dans l'app Pebble du téléphone, sans compte ni serveur. | Demandé | Oui |
| PRG-9 | La montre garde jusqu'à 16 programmes, utilisables sans téléphone. | À valider | Oui |

## 2. Déroulé d'une séance

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| SEA-1 | La montre chronomètre les phases d'exercice et de repos. | Demandé | Oui |
| SEA-2 | Le départ de l'exercice suivant peut être annulé s'il a été lancé par erreur. | Demandé | Oui |
| SEA-3 | L'annulation est possible pendant 10 secondes, avec le bouton du haut. Le repos reprend là où il en serait, et la série annulée n'est pas enregistrée. | À valider | Oui |
| SEA-4 | Le repos a deux écrans : la saisie des répétitions de l'exercice précédent, puis, une fois validée, l'annonce de l'exercice suivant. | Demandé | Oui |
| SEA-5 | Les deux écrans de repos partagent le même chronomètre, qui n'est pas remis à zéro. | Demandé | Oui |
| SEA-13 | L'écran d'annonce porte la mention « À venir » au-dessus du nom de l'exercice suivant. | Demandé | Oui |
| SEA-9 | Si la saisie n'est pas validée, elle reste affichée jusqu'à la fin du repos, sans annonce. Le nombre affiché est retenu et l'exercice suivant démarre. | Demandé | Oui |
| SEA-10 | Depuis l'annonce, le bouton du haut revient à la saisie. | À valider | Oui |
| SEA-11 | Après une série sans répétitions à saisir, l'annonce s'affiche directement. | À valider | Oui |
| SEA-12 | Après la dernière série, la montre attend la validation des répétitions avant le bilan. | À valider | Oui |
| SEA-6 | Une série à durée ou à distance définie s'arrête seule. | À valider | Oui |
| SEA-7 | La montre vibre à 3, 2 et 1 seconde de la fin d'une phase, et au départ d'une série. | À valider | Oui |
| SEA-8 | La pause permet de reprendre, de passer l'exercice ou de terminer la séance. | À valider | Oui |

## 3. Écrans de la montre

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| ECR-1 | Chaque exercice a une animation, dans le style de Grease the Groove. | Demandé | Oui, 36 mouvements |
| ECR-2 | Le rôle de chaque bouton est indiqué par une icône placée en face de lui. | Demandé | Oui |
| ECR-4 | La bande des icônes est étroite : 20 pixels au lieu de 34 sur la Time 2. | Demandé, largeur à valider | Oui |
| ECR-3 | Le mode jour (fond blanc) et le mode nuit (fond noir) se choisissent dans les réglages. | À valider | Oui |

## 4. Cœur, mouvements et GPS

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| CAP-1 | La montre surveille la fréquence cardiaque pendant la séance. | Demandé | Oui |
| CAP-2 | Les mouvements sont enregistrés, pour pouvoir détecter les répétitions plus tard. | Demandé | Oui |
| CAP-3 | La trace GPS d'une course est enregistrée si le téléphone est disponible. | Demandé | Non |
| CAP-4 | Les données des capteurs ne sont enregistrées que si le téléphone est disponible. | Demandé | Non, le brouillon les garde encore sur la montre |
| CAP-5 | Sans téléphone, la séance se déroule quand même, sans trace GPS ni enregistrement des capteurs. | Demandé | Partiel |
| CAP-6 | Sans téléphone, la montre garde seulement les résultats (séries, répétitions, durées) et les transmet à la prochaine connexion. | Demandé | Partiel |
| CAP-7 | Si le téléphone se déconnecte en pleine séance, l'enregistrement s'interrompt puis reprend, et le trou est signalé dans l'historique. | À valider | Non |
| CAP-8 | L'accéléromètre est enregistré à 25 mesures par seconde pendant les exercices, pas pendant la course. | À valider | Oui |
| CAP-9 | En course, la distance vient du GPS du téléphone, sinon du podomètre de la montre. L'écran indique la source. | À valider | Affichage seulement |
| CAP-10 | La couleur du cœur suit la zone d'effort, et une alerte vibre au-dessus d'un seuil réglable. | À valider | Oui |
| CAP-11 | La première version ne compte pas les répétitions seule. Les séries confirmées par Julien servent à mettre au point le comptage. | Demandé | Oui |

## 5. Données et échanges

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| DON-1 | L'historique sur le téléphone montre les séances, les séries et la courbe cardiaque. | À valider | Oui |
| DON-2 | Les données des capteurs restent sur le téléphone dans un premier temps. | Demandé | Oui |
| DON-3 | Chaque séance peut être envoyée dans Google Drive, par la connexion Google classique (choix de Julien). | Reporté | Non |
| DON-4 | La trace GPS s'exporte au format GPX. | À valider | Non |
| DON-5 | La montre et le téléphone échangent par AppMessage, le protocole Bluetooth de Pebble, en paquets numérotés, confirmés et renvoyés si besoin. | À valider | Oui |
| DON-6 | Le contenu des paquets est décrit en Protobuf (nanopb sur la montre). | Demandé | Non, le brouillon a un format binaire maison |
| DON-7 | Plusieurs entraînements à la suite dans la même journée sont fusionnés en une seule séance enregistrée. | Demandé | Oui |
| DON-8 | La fusion s'applique si moins d'une heure sépare deux entraînements, quel que soit le programme. Le détail garde chaque programme séparé. | Demandé | Oui |
| DON-9 | Un plugin Pebble, livré avec l'application, enregistre chaque séance (mouvements, cœur, trace GPS) comme fichier dans un dossier du téléphone choisi par Julien. Il demande l'app Pebble 2.0.0, ou 1.16 à 1.18 avec l'option Plugins. | À valider | Non |

### Pebble Health et Google Fit

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| SAN-1 | L'application s'intègre à Pebble Health, à sa synchronisation avec Google Fit, ou aux deux. | Demandé | Partiel |
| SAN-2 | Le cœur mesuré pendant la séance et les pas passent par Pebble Health, que l'app Pebble copie vers Health Connect, lu par Google Fit. | Demandé | Cœur mesuré, copie non essayée |
| SAN-3 | Une petite app Android inscrit chaque séance (nom, durée, type) dans Health Connect, dans une deuxième étape. | Demandé | Non |
| SAN-5 | [Health Bridge](https://github.com/semagess/pebble-health-bridge), app Android libre (MIT), remplace l'app de SAN-3 et inscrit chaque séance (type et durée, sans nom ni répétitions) dès la première version. | À valider | Non |
| SAN-4 | Une course détectée par la montre et inscrite par l'app Android n'apparaît qu'une fois. | À valider | Non |

Une application de montre peut lire Pebble Health, mais aucune fonction n'est prévue pour y écrire une séance. L'accès direct à Google Fit est fermé aux nouvelles applications depuis mai 2024. Health Connect est donc la voie retenue.

### Messages Protobuf envisagés

| Message | Sens | Contenu |
|---|---|---|
| `Program` | Téléphone vers montre | Nom, blocs, exercices, objectifs, repos |
| `Settings` | Téléphone vers montre | Cœur, affichage, vibrations, enregistrement |
| `SetResult` | Montre vers téléphone | Exercice, objectif, répétitions, durée, cœur moyen et maximal |
| `AccelBatch` | Montre vers téléphone | Heure de début et 25 mesures, codées en écarts (`repeated sint32`) |
| `HeartRate` | Montre vers téléphone | Heure et battements par minute |
| `RunProgress` | Téléphone vers montre | Distance et allure calculées par GPS |
| `Ack` | Les deux sens | Numéro du dernier paquet bien reçu |

## 6. Contraintes techniques

| N° | Exigence | Statut |
|---|---|---|
| TEC-1 | La montre de Julien est une Pebble Time 2. | Demandé |
| TEC-2 | La première version vise la Time 2 seule. | Demandé |
| TEC-5 | Les écrans sont maquettés aussi sur Pebble Round 2 et Pebble 2 HR. | Demandé |
| TEC-3 | L'application tient dans les 128 Ko de mémoire permis (le brouillon en occupe environ 44). | Contrainte de la montre |
| TEC-4 | Le code ou les images repris respectent la licence de leur auteur et le citent. | À valider |

## 7. Points à éclaircir

1. **Le téléphone est supposé être un Android**, ce que Julien doit confirmer. Sur iPhone, l'app Pebble peut être suspendue en arrière-plan, ce qui peut trouer la trace GPS.
2. **La trace GPS avec l'écran du téléphone éteint** est à essayer en vrai avant de s'engager sur CAP-3.
3. **L'autonomie** avec le cœur mesuré en continu est à mesurer sur la montre.

4. **La copie vers Health Connect** est à essayer sur le téléphone de Julien : un utilisateur de Time 2 signale que [le cœur et les pas n'arrivent pas](https://github.com/coredevices/mobileapp/issues/469) avec la version 1.15.0.1 de l'app Pebble.
5. **La Pebble 2 HR** n'a que 64 Ko de mémoire et 4 Ko de stockage : il reste environ 21 Ko libres avant d'ajouter Protobuf.

## 8. Historique

| Date | Changement |
|---|---|
| 29 décembre 2026 | Demande initiale, puis demande de valider les écrans et l'architecture avant de développer. |
| 30 décembre 2026 | Mode jour, trois types de course, Google Drive, Protobuf, écran de composition, glisser-déposer, icônes des boutons, annulation d'un départ, trace GPS, règle sans téléphone. Création de ce recueil. |
| 30 décembre 2026, deuxièmes retours | Deux écrans de repos, bande d'icônes réduite, maquettes Round 2 et Pebble 2 HR, fusion des entraînements, Google Drive reporté, Pebble Health et Google Fit. Choix de Julien relevés dans le document : app Pebble sans compte, répétitions confirmées à la main, résultats gardés sans téléphone, Protobuf, Time 2 seule. |
| 30 décembre 2026, retouche | Mention « À venir » sur l'écran d'annonce. Choix de Julien relevés dans le document : app Android dans une deuxième étape, fusion à moins d'une heure, saisie gardée jusqu'à la fin du repos. |
| 30 décembre 2026, plugins | Propositions : Health Bridge et plugin d'enregistrement de fichiers. |
