# Workout builder : recueil des spécifications

Application de sport pour Pebble Time 2. Version du 30 décembre 2026.

Chaque exigence a un numéro stable et un statut :

- **Demandé** : Julien l'a demandé ou approuvé.
- **À valider** : proposition qui attend l'accord de Julien.
- **Reporté** : prévu, mais pas dans la première version.
- **Abandonné** : écarté par Julien.

La colonne « Réalisé » dit ce que la version 0.5.1 contient. Elle a tourné dans l'émulateur, pas encore sur une vraie montre. Les écrans et le schéma d'architecture sont dans le [document à valider](https://claude.ai/artifact/JXS5Jf17gjb9NjNQKjBNzy).

## 1. Programmes

| N° | Exigence | Statut | Réalisé |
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
| PRG-10 | Les programmes et les réglages s'enregistrent automatiquement dans le téléphone pendant la saisie, même si on change d'application ou si on verrouille le téléphone. | Demandé | Oui, à essayer sur le vrai téléphone |
| PRG-11 | La suppression d'un programme, d'un bloc ou d'un exercice peut être annulée pendant 8 secondes. | À valider | Oui |

## 2. Déroulé d'une séance

| N° | Exigence | Statut | Réalisé |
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

| N° | Exigence | Statut | Réalisé |
|---|---|---|---|
| ECR-1 | Chaque exercice a une animation, avec des personnages différents de ceux de Grease the Groove. | Demandé | Oui, 38 mouvements |
| ECR-7 | Le personnage se choisit dans les réglages : athlète homme, athlète femme, pictogramme, mannequin, robot ou gros nounours. | Demandé | Oui |
| ECR-8 | Le personnage par défaut est l'athlète homme. | À valider | Oui |
| ECR-9 | L'application et sa page de réglages sont en anglais par défaut. | Demandé | Oui |
| ECR-10 | Le français reste disponible, à choisir dans les réglages. Les noms des exercices et des programmes d'exemple suivent la langue. | À valider | Oui |
| ECR-11 | Le catalogue contient le bateau, le twist russe et le sit-up en chaise. | Demandé | Oui |
| ECR-12 | Julien valide chaque nouvelle animation avant qu'elle soit codée. | Demandé | Oui |
| ECR-2 | Le rôle de chaque bouton est indiqué par une icône placée en face de lui. | Demandé | Oui |
| ECR-4 | La bande des icônes est étroite : 20 pixels au lieu de 34 sur la Time 2. | Demandé, largeur à valider | Oui |
| ECR-3 | L'affichage a trois modes au choix dans les réglages : jour (fond blanc), nuit (fond noir) et système. | Demandé | Oui |
| ECR-5 | Le mode système suit le mode sombre réglé pour la montre dans l'app Pebble, horaires compris. Il faut l'app 1.16 ou plus récente ; si le réglage est illisible, la montre reste en mode nuit. | À valider | Oui, à essayer en vrai |

## 4. Cœur, mouvements et GPS

| N° | Exigence | Statut | Réalisé |
|---|---|---|---|
| CAP-1 | La montre surveille la fréquence cardiaque pendant la séance. | Demandé | Oui |
| CAP-2 | Les mouvements sont enregistrés, pour pouvoir détecter les répétitions plus tard. | Demandé | Oui |
| CAP-3 | La trace GPS d'une course est enregistrée si le téléphone est disponible. | Demandé | Oui, à essayer avec un vrai téléphone |
| CAP-4 | Les données des capteurs ne sont enregistrées que si le téléphone est disponible. | Demandé | Oui |
| CAP-5 | Sans téléphone, la séance se déroule quand même, sans trace GPS ni enregistrement des capteurs. | Demandé | Oui |
| CAP-6 | Sans téléphone, la montre garde seulement les résultats (séries, répétitions, durées) et les transmet à la prochaine connexion. | Demandé | Oui |
| CAP-7 | Si le téléphone se déconnecte en pleine séance, l'enregistrement s'interrompt puis reprend, et le trou est signalé dans l'historique. | À valider | Oui |
| CAP-8 | L'accéléromètre est enregistré à 25 mesures par seconde pendant les exercices, pas pendant la course. | À valider | Oui |
| CAP-9 | En course, la distance vient du GPS du téléphone, sinon du podomètre de la montre. L'écran indique la source. | À valider | Oui, GPS à essayer en vrai |
| CAP-10 | La couleur du cœur suit la zone d'effort, et une alerte vibre au-dessus d'un seuil réglable. | À valider | Oui |
| CAP-11 | La première version ne compte pas les répétitions seule. Les séries confirmées par Julien servent à mettre au point le comptage. | Demandé | Oui |

## 5. Données et échanges

| N° | Exigence | Statut | Réalisé |
|---|---|---|---|
| DON-1 | L'historique sur le téléphone montre les séances, les séries et la courbe cardiaque. | À valider | Oui |
| DON-2 | Les données des capteurs restent sur le téléphone dans un premier temps. | Demandé | Oui |
| DON-3 | Chaque séance peut être envoyée dans Google Drive, par la connexion Google classique (choix de Julien). | Reporté | Non |
| DON-4 | La trace GPS s'exporte au format GPX. | À valider | Oui |
| DON-5 | La montre et le téléphone échangent par AppMessage, le protocole Bluetooth de Pebble, en paquets numérotés, confirmés et renvoyés si besoin. | À valider | Oui |
| DON-6 | Le contenu des paquets est décrit en Protobuf (nanopb sur la montre). | Demandé | Oui |
| DON-7 | Plusieurs entraînements à la suite dans la même journée sont fusionnés en une seule séance enregistrée. | Demandé | Oui |
| DON-8 | La fusion s'applique si moins d'une heure sépare deux entraînements, quel que soit le programme. Le détail garde chaque programme séparé. | Demandé | Oui |
| DON-9 | Un plugin Pebble, livré avec l'application, enregistre chaque séance (mouvements, cœur, trace GPS) comme fichier dans un dossier du téléphone choisi par Julien. Il demande l'app Pebble 2.0.0, ou 1.16 à 1.18 avec l'option Plugins. | Abandonné | Non |

### Pebble Health et Google Fit

| N° | Exigence | Statut | Réalisé |
|---|---|---|---|
| SAN-1 | L'application s'intègre à Pebble Health, à sa synchronisation avec Google Fit, ou aux deux. | Demandé | Partiel |
| SAN-2 | Le cœur mesuré pendant la séance et les pas passent par Pebble Health, que l'app Pebble copie vers Health Connect, lu par Google Fit. | Demandé | Cœur mesuré, copie non essayée |
| SAN-3 | Une petite app Android inscrit chaque séance (nom, durée, type) dans Health Connect, dans une deuxième étape. | Demandé | Non |
| SAN-5 | [Health Bridge](https://github.com/semagess/pebble-health-bridge), app Android libre (MIT), remplace l'app de SAN-3 et inscrit chaque séance (type et durée, sans nom ni répétitions) dès la première version. | Abandonné | Non |
| SAN-4 | Une course détectée par la montre et inscrite par l'app Android n'apparaît qu'une fois. | À valider | Non |

Une application de montre peut lire Pebble Health, mais aucune fonction n'est prévue pour y écrire une séance. L'accès direct à Google Fit est fermé aux nouvelles applications depuis mai 2024. Health Connect est donc la voie retenue.

### Messages Protobuf

Ils sont définis dans `proto/workout.proto`. La montre envoie `ToPhone` (blocs du journal, demandes au GPS) et reçoit `ToWatch` (réglages, programmes, confirmations, distance GPS).

## 6. Contraintes techniques

| N° | Exigence | Statut |
|---|---|---|
| TEC-1 | La montre de Julien est une Pebble Time 2. | Demandé |
| TEC-2 | La première version vise la Time 2 seule. | Demandé |
| TEC-5 | Les écrans sont maquettés aussi sur Pebble Round 2 et Pebble 2 HR. | Demandé |
| TEC-3 | L'application tient dans les 128 Ko de mémoire permis (la version 0.2.0 en occupe environ 56, la 0.4.0 environ 63). | Contrainte de la montre |
| TEC-4 | Le code ou les images repris respectent la licence de leur auteur et le citent. | À valider |

## 7. Points à éclaircir

1. **Le téléphone est supposé être un Android**, ce que Julien doit confirmer. Sur iPhone, l'app Pebble peut être suspendue en arrière-plan, ce qui peut trouer la trace GPS.
2. **La trace GPS avec l'écran du téléphone éteint** est à essayer en vrai.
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
| 30 décembre 2026, version 0.2.0 | Julien lance le développement, puis demande de faire sans plugins : plugin de fichiers et Health Bridge abandonnés. Protobuf, trace GPS et règle sans téléphone réalisés. |
| 30 décembre 2026, version 0.2.1 | Mode système ajouté. Réglage « Mise en position » renommé « Temps pour se placer ». |
| 31 décembre 2026, version 0.3.0 | Six personnages au choix remplacent la figure en bâtons, trop proche de Grease the Groove. |
| 31 décembre 2026, publication | Version 0.3.0 mise en ligne sur le store Pebble, visible par tous. |
| 31 décembre 2026, version 0.3.1 | L'app s'appelle désormais « Workout builder », car d'autres apps du store portent un nom proche de « Workout ». |
| 31 décembre 2026, version 0.4.0 | Anglais par défaut sur la montre, dans les réglages et sur la fiche du store. Français au choix. Mise en ligne sur le store le même jour. |
| 31 décembre 2026, version 0.4.1 | Enregistrement automatique, après la perte de deux programmes. Un « % » dans un nom ne fait plus échouer l'enregistrement. |
| 31 décembre 2026, version 0.5.0 | Trois exercices ajoutés, et animations des burpees, des jumping jacks et du gainage latéral refaites, toutes validées par Julien. Mise en ligne sur le store le même jour. |
| 31 décembre 2026, version 0.5.1 | Icône noire dans la liste des apps de la montre : la blanche se confondait avec le fond. Mise en ligne le 1er janvier 2027. |
