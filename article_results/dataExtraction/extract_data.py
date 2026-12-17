"""Create data.csv and dataArchive.csv from the training logs.

* data.csv: scores and statistics of the best individual, for each logged generation of each run;
* dataArchive.csv: score and statistics of each individual of the final MAP-Elites archives.
"""
import re

import pandas as pd
from joblib import Parallel, delayed

from common import archiveSizes, createParser, listRuns, readOutputFolder, stopIfErrors

# Columns of the training logs (.std files) -> columns of data.csv
columnMapping = {
    "U_Min": "MinTraining",
    "U_Avg": "AvgTraining",
    "U_Max": "MaxTraining",
    "U_Min.1": "MinValidation",
    "U_Avg.1": "AvgValidation",
    "U_Max.1": "MaxValidation",
    "R_Min": "MinTrainingScore",
    "R_Avg": "AvgTrainingScore",
    "R_Max": "MaxTrainingScore",
    "R_Min.1": "MinValidationScore",
    "R_Avg.1": "AvgValidationScore",
    "R_Max.1": "MaxValidationScore",
    "Min": "MinTraining",
    "Avg": "AvgTraining",
    "Max": "MaxTraining",
    "Min.1": "MinValidation",
    "Avg.1": "AvgValidation",
    "Max.1": "MaxValidation",
}

# The validation scores of these runs are not reliable, because the same episode was repeated.
# They are replaced by the training scores (see "Known differences with the article" in the README).
trainingScoreFolders = [
    "MAP_ELITES_ACTION_VALUES_s1000",
    "MAP_ELITES_ACTION_VALUES_s2000",
    "MAP_ELITES_ACTION_VALUES_s10000",
    "NOVELTY_FeetContact",
    "NOVELTY_ActionValues",
    "NOVELTY_NbInstr",
]


def lastFloat(line):
    """Return the number at the end of a line, or None if there is none."""
    words = line.split()
    return float(words[-1]) if len(words) > 1 and "nan" not in line else None


def parseBestPolicyStats(filepath, nbGen):
    """Read a bestPolicyStats file and return one row per generation, from 0 to nbGen."""
    generations = []
    data = None
    program = None  # "Context" or "Action", depending on the section being read

    with open(filepath) as file:
        for line in file:
            line = line.strip()

            if line.startswith("Generation"):
                # The file can contain more generations than the training log
                if data is not None and data["Gen"] == nbGen:
                    break
                data = {
                    "Gen": int(line.split()[1]),
                    "ContextProgram": 0, "ContextLine": None, "ContextIntr": None, "ContextUse": None,
                    "ActionProgram": 0, "ActionLine": None, "ActionIntr": None, "ActionUse": None,
                    "DH0accesses": None, "DH0loc": None, "DH1accesses": None, "DH1loc": None,
                }
                generations.append(data)
                program = "Context"

            # Programs
            elif "Context Program" in line:
                program = "Context"
            elif "Action Program" in line:
                program = "Action"
            elif line.startswith("Programs:"):
                data[f"{program}Program"] = int(line.split()[-1])
            elif line.startswith("Line/prog"):
                data[f"{program}Line"] = lastFloat(line)
            elif line.startswith("Intr/prog"):
                data[f"{program}Intr"] = lastFloat(line)
            elif line.startswith("Use/prog"):
                data[f"{program}Use"] = lastFloat(line)
            elif line.startswith("Use/instr") and program == "Action":
                for instruction, nbUses in re.findall(r"\{(\d+),(\d+)\}", line):
                    data[f"ActionInstr_{instruction}"] = int(nbUses)

            # Data read by the programs
            elif line.startswith("### DataHandler"):
                handler = f"DH{int(line.split()[2])}"
            elif "Accesses:" in line:
                data[f"{handler}accesses"] = int(line.split()[-1])
            elif "Locations:" in line:
                data[f"{handler}loc"] = int(line.split()[-1])
            elif line.startswith("{"):
                for location, nbAccesses in re.findall(r"\{(\d+),(\d+)\}", line):
                    data[f"{handler}_{location}"] = int(nbAccesses)

    df = pd.DataFrame(generations)
    df = df.astype({col: float for col in df.columns if col != "Gen"}).fillna(0)

    def columnsStartingWith(prefix):
        return sorted(col for col in df.columns if col.startswith(prefix))

    df = df[
        ["Gen", "ContextProgram", "ContextLine", "ContextIntr", "ContextUse",
         "ActionProgram", "ActionLine", "ActionIntr", "ActionUse"]
        + columnsStartingWith("ActionInstr_")
        + ["DH0accesses", "DH0loc"] + columnsStartingWith("DH0_")
        + ["DH1accesses", "DH1loc"] + columnsStartingWith("DH1_")
    ].copy()

    df["ActionLineUseful"] = (df["ActionLine"] - df["ActionIntr"]) * df["ActionProgram"] \
        + (df["ContextLine"] - df["ContextIntr"]) * df["ContextProgram"]

    # Only the generations where the best individual changes are in the file: fill the others
    return df.set_index("Gen").reindex(range(nbGen + 1)).ffill().reset_index()


def parseArchiveStats(filepath):
    """Read the statistics of one individual of an archive."""
    data = {"ActionProgram": 0, "ActionLine": 0, "ActionIntr": 0, "ActionInstr": 0}
    actionSection = False

    with open(filepath) as file:
        for line in file:
            line = line.strip()
            if "Context Program" in line:
                actionSection = False
            elif "Action Program" in line:
                actionSection = True
            elif not actionSection:
                continue
            elif line.startswith("Programs:"):
                data["ActionProgram"] = int(line.split()[-1])
            elif line.startswith("Line/prog"):
                data["ActionLine"] = lastFloat(line) or 0
            elif line.startswith("Intr/prog"):
                data["ActionIntr"] = lastFloat(line) or 0
            elif line.startswith("Use/instr"):
                data["ActionInstr"] = len(re.findall(r"\{(\d+),(\d+)\}", line))

    data["ActionLineUseful"] = (data["ActionLine"] - data["ActionIntr"]) * data["ActionProgram"]
    return data


def readTraining(folderInfo, env, seed):
    """Return the rows of data.csv for one run."""
    path = folderInfo.path(env)
    suffix = folderInfo.suffix(env, seed)

    df = pd.read_csv(path / f"out.{suffix}.std", sep=r"\s+", skiprows=1).dropna().reset_index(drop=True)
    # A corrupted line in a log turns these columns into floats
    df = df.astype({"Gen": int, "NbVert": int, "NbActR": int, "NbTeamR": int})
    df["environment"] = env
    df["seed"] = seed
    df["folder"] = folderInfo.folderName
    df["order"] = folderInfo.order
    df = df.rename(columns=columnMapping)
    df["Overfit"] = df["MaxTraining"] - df["MaxValidation"]
    df["type"] = folderInfo.typeStr

    stats = parseBestPolicyStats(path / f"bestPolicyStats.{suffix}.md", df["Gen"].max())
    return pd.merge(df, stats, on="Gen", how="inner")


def readArchive(folderInfo, env, seed, archive):
    """Return the rows of dataArchive.csv for one archive of one run."""
    path = folderInfo.path(env)
    suffix = folderInfo.suffix(env, seed)

    # The last line contains the scores of the final archive, after the generation number
    with open(path / f"archive_{archive}.{suffix}.csv") as file:
        for line in file:
            pass
    scores = [float(score) for score in line.split(",")[1:]]

    statsFolder = path / f"archiveStats_{archive}"
    if not statsFolder.is_dir():
        raise FileNotFoundError(statsFolder)

    rows = []
    for archiveIndex in range(archiveSizes[env]):
        statsFile = statsFolder / f"out_best_stats_{archiveIndex}.{suffix}.md"
        if not statsFile.exists():
            continue  # Empty cell
        rows.append({
            **parseArchiveStats(statsFile),
            "environment": env,
            "seed": seed,
            "score": scores[archiveIndex],
            "folder": folderInfo.folderName,
            "archiveName": archive,
            "archiveIndex": archiveIndex,
            "order": folderInfo.order,
        })
    if not rows:
        raise FileNotFoundError(f"No file for {suffix} in {statsFolder}")
    return pd.DataFrame(rows)


def readRun(folderInfo, env, seed):
    """Return the training data, the archives and the errors of one run."""
    try:
        training = readTraining(folderInfo, env, seed)
        archives = [readArchive(folderInfo, env, seed, archive) for archive in folderInfo.archives]
        return training, archives, None
    except Exception as error:
        return None, [], f"{env}/{folderInfo.folderName}, seed {seed}: {error!r}"


if __name__ == "__main__":
    output = readOutputFolder(createParser("Create data.csv and dataArchive.csv from the training logs.").parse_args())

    results = Parallel(n_jobs=-1, verbose=5)(delayed(readRun)(*run) for run in listRuns())
    stopIfErrors([error for _, _, error in results if error])

    df = pd.concat([training for training, _, _ in results], ignore_index=True)
    rows = df["folder"].isin(trainingScoreFolders)
    df.loc[rows, "MaxValidation"] = df.loc[rows, "MaxTraining"]
    df.to_csv(output / "data.csv")

    dfArchive = pd.concat([archive for _, archives, _ in results for archive in archives], ignore_index=True)
    dfArchive.to_csv(output / "dataArchive.csv")

    print(f"{len(results)} runs, {len(dfArchive)} individuals in the archives")
