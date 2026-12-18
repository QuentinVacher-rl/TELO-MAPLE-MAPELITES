
import os

# This file is just to fix an issue in the logs file when they last more than 100_000 seconds... (the timing column logs is mixed with another one)

# Dossier racine à parcourir
from pathlib import Path
racine = Path(__file__).resolve().parent / "hopper/MAP_ELITES_ACTION_VALUES"

step = 126

# Parcours de tous les fichiers dans le dossier et sous-dossiers
for dossier, sous_dossiers, fichiers in os.walk(racine):
    for fichier in fichiers:
        if fichier.endswith(".std"):
            chemin_fichier = os.path.join(dossier, fichier)

            # Lire le fichier
            with open(chemin_fichier, "r", encoding="utf-8") as f:
                lignes = f.readlines()

            # Modifier les lignes
            lignes_modifiees = []
            for i, ligne in enumerate(lignes):
                if i > 1 and len(ligne) > step:
                    ligne_modifiee = ligne[:step] + " " + ligne[step:]
                    lignes_modifiees.append(ligne_modifiee)
                else:
                    lignes_modifiees.append(ligne)
            

            # Sauvegarder les modifications
            with open(chemin_fichier, "w", encoding="utf-8") as f:
                f.writelines(lignes_modifiees)


