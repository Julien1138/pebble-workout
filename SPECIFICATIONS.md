# Workout : recueil des spécifications

Application de sport pour Pebble Time 2. Version du 30 décembre 2026.

Chaque exigence a un numéro stable et un statut :

- **Demandé** : Julien l'a demandé ou approuvé.
- **À valider** : proposition qui attend l'accord de Julien.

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
| PRG-8 | La configuration se fait dans l'app Pebble du téléphone, sans compte ni serveur. | À valider | Oui |
| PRG-9 | La montre garde jusqu'à 16 programmes, utilisables sans téléphone. | À valider | Oui |

## 2. Déroulé d'une séance

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| SEA-1 | La montre chronomètre les phases d'exercice et de repos. | Demandé | Oui |
| SEA-2 | Le départ de l'exercice suivant peut être annulé s'il a été lancé par erreur. | Demandé | Oui |
| SEA-3 | L'annulation est possible pendant 10 secondes, avec le bouton du haut. Le repos reprend là où il en serait, et la série annulée n'est pas enregistrée. | À valider | Oui |
| SEA-4 | Les répétitions faites se corrigent pendant le repos, avec les boutons haut et bas. | À valider | Oui |
| SEA-5 | Après la dernière série, la montre attend la confirmation des répétitions avant le bilan. | À valider | Oui |
| SEA-6 | Une série à durée ou à distance définie s'arrête seule. | À valider | Oui |
| SEA-7 | La montre vibre à 3, 2 et 1 seconde de la fin d'une phase, et au départ d'une série. | À valider | Oui |
| SEA-8 | La pause permet de reprendre, de passer l'exercice ou de terminer la séance. | À valider | Oui |

## 3. Écrans de la montre

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| ECR-1 | Chaque exercice a une animation, dans le style de Grease the Groove. | Demandé | Oui, 36 mouvements |
| ECR-2 | Le rôle de chaque bouton est indiqué par une icône placée en face de lui. | Demandé | Oui |
| ECR-3 | Le mode jour (fond blanc) et le mode nuit (fond noir) se choisissent dans les réglages. | À valider | Oui |

## 4. Cœur, mouvements et GPS

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| CAP-1 | La montre surveille la fréquence cardiaque pendant la séance. | Demandé | Oui |
| CAP-2 | Les mouvements sont enregistrés, pour pouvoir détecter les répétitions plus tard. | Demandé | Oui |
| CAP-3 | La trace GPS d'une course est enregistrée si le téléphone est disponible. | Demandé | Non |
| CAP-4 | Les données des capteurs ne sont enregistrées que si le téléphone est disponible. | Demandé | Non, le brouillon les garde encore sur la montre |
| CAP-5 | Sans téléphone, la séance se déroule quand même, sans trace GPS ni enregistrement des capteurs. | Demandé | Partiel |
| CAP-6 | Sans téléphone, la montre garde seulement les résultats (séries, répétitions, durées) et les transmet à la prochaine connexion. | À valider | Partiel |
| CAP-7 | Si le téléphone se déconnecte en pleine séance, l'enregistrement s'interrompt puis reprend, et le trou est signalé dans l'historique. | À valider | Non |
| CAP-8 | L'accéléromètre est enregistré à 25 mesures par seconde pendant les exercices, pas pendant la course. | À valider | Oui |
| CAP-9 | En course, la distance vient du GPS du téléphone, sinon du podomètre de la montre. L'écran indique la source. | À valider | Affichage seulement |
| CAP-10 | La couleur du cœur suit la zone d'effort, et une alerte vibre au-dessus d'un seuil réglable. | À valider | Oui |
| CAP-11 | La première version ne compte pas les répétitions seule. Les séries confirmées par Julien servent à mettre au point le comptage. | À valider | Oui |

## 5. Données et échanges

| N° | Exigence | Statut | Maquette |
|---|---|---|---|
| DON-1 | L'historique sur le téléphone montre les séances, les séries et la courbe cardiaque. | À valider | Oui |
| DON-2 | Chaque séance peut être envoyée dans le Google Drive de Julien. | À valider | Non |
| DON-3 | L'envoi passe par un petit script Google Apps Script, installé une fois dans le compte de Julien. | À valider | Non |
| DON-4 | La trace GPS s'exporte au format GPX. | À valider | Non |
| DON-5 | La montre et le téléphone échangent par AppMessage, le protocole Bluetooth de Pebble, en paquets numérotés, confirmés et renvoyés si besoin. | À valider | Oui |
| DON-6 | Le contenu des paquets est décrit en Protobuf (nanopb sur la montre). | À valider | Non, le brouillon a un format binaire maison |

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
| TEC-2 | La première version vise la Time 2 seule ; les autres modèles pourront suivre. | À valider |
| TEC-3 | L'application tient dans les 128 Ko de mémoire permis (le brouillon en occupe environ 42). | Contrainte de la montre |
| TEC-4 | Le code ou les images repris respectent la licence de leur auteur et le citent. | À valider |

## 7. Points à éclaircir

1. **Le téléphone est supposé être un Android**, ce que Julien doit confirmer. Sur iPhone, l'app Pebble peut être suspendue en arrière-plan, ce qui peut trouer la trace GPS.
2. **La trace GPS avec l'écran du téléphone éteint** est à essayer en vrai avant de s'engager sur CAP-3.
3. **L'autonomie** avec le cœur mesuré en continu est à mesurer sur la montre.

## 8. Historique

| Date | Changement |
|---|---|
| 29 décembre 2026 | Demande initiale, puis demande de valider les écrans et l'architecture avant de développer. |
| 30 décembre 2026 | Mode jour, trois types de course, Google Drive, Protobuf, écran de composition, glisser-déposer, icônes des boutons, annulation d'un départ, trace GPS, règle sans téléphone. Création de ce recueil. |
