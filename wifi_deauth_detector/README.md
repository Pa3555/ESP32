# Détecteur passif d'attaques WiFi (deauth/disassoc)

Ce sketch met l'ESP32 en mode écoute passive ("promiscuous") et compte les
trames de gestion **deauthentication** et **disassociation** captées dans
l'air. Une fréquence anormalement élevée de ces trames est la signature
classique d'une attaque visant à déconnecter en boucle des appareils d'un
WiFi.

**Important : ce sketch n'émet aucun paquet.** Il se contente d'écouter,
ce qui est légal et inoffensif — contrairement à un outil qui *enverrait*
des deauth (qui serait une attaque DoS).

## Utilisation

1. (Optionnel mais recommandé) Renseigne `TARGET_BSSID` avec l'adresse MAC
   de ta box, pour savoir si les trames suspectes visent spécifiquement
   ton réseau (et pas juste le voisinage).
2. Flashe l'ESP32, ouvre le moniteur série à 115200 bauds.
3. Laisse tourner pendant tes périodes de coupures WiFi habituelles.

## Interprétation

- Quelques trames deauth/disassoc de temps en temps = normal (déconnexions
  légitimes d'appareils, roaming, etc.).
- Un pic soutenu (`SUSPECT` affiché, seuil par défaut : 10 trames / 10s)
  pendant que tu observes une coupure = forte indication d'une attaque de
  désauthentification en cours.
- Si tu ne vois jamais de pic alors que ton WiFi se coupe quand même, le
  problème vient probablement d'autre chose (interférences, surchauffe de
  la box, congestion du canal, problème de FAI...) — pas d'une attaque.

## Pour aller plus loin

- Si tu confirmes une attaque, la meilleure protection est d'activer
  **PMF / 802.11w** (Protected Management Frames) si ta box le permet :
  cela rend les trames de gestion infalsifiables et neutralise les
  attaques de deauth.
- Vérifie aussi le changelog des mises à jour de ta box : les fabricants
  y indiquent souvent l'ajout du support PMF/WPA3.
