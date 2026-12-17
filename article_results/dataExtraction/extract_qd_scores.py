"""Create dataQDScores.csv from the archive logs (archive_*.csv).

The QD-Score and the Coverage of each archive are computed every 50 generations:
* QD-Score: sum of the positive scores of the archive;
* Coverage: proportion of filled cells.

With --cells, dataArchiveCells.csv is also created. It contains the score of each cell for the same
generations (about 520 MB). The notebook does not use it.
"""
import pandas as pd
from joblib import Parallel, delayed

from common import archiveSizes, createParser, listRuns, readOutputFolder, stopIfErrors

# Names used in the notebook
legendNames = {
    ("MAP_ELITES_FEET_CONTACT", "FeetContact"): "MAPLE_FC",
    ("MAP_ELITES_ACTION_VALUES", "ActionValues"): "MAPLE_AV",
    ("MAP_ELITES_NB_INSTR", "NbInstr"): "MAPLE_NI",
    ("MAP_ELITES_ACTION_VALUES__NB_INSTR", "ActionValues"): "MAPLE_DOUBLE_AV",
    ("MAP_ELITES_ACTION_VALUES__NB_INSTR", "NbInstr"): "MAPLE_DOUBLE_NI",
}


def readCells(folderInfo, env, seed, archive):
    """Return the score of each cell every 50 generations (one line per generation, nan for empty cells)."""
    path = folderInfo.path(env) / f"archive_{archive}.{folderInfo.suffix(env, seed)}.csv"

    # The files are large: only the needed lines are converted.
    # Each line contains the generation, then the score of each cell.
    lines = []
    with open(path) as file:
        next(file)  # Header
        for line in file:
            generation = int(line[:line.index(",")])
            if generation > 0 and generation % 50 == 0:
                lines.append(line)
    if generation % 50 != 0:
        lines.append(line)  # Last generation of a stopped run

    values = [[float(value) for value in line.split(",")] for line in lines]
    cells = pd.DataFrame(values).rename(columns={0: "generation"}).set_index("generation")
    cells.columns = range(cells.shape[1])
    return cells


def computeQDScores(cells, folderInfo, env, seed, archive):
    """Return the QD-Score and the Coverage of one archive during the training."""
    cells = cells.fillna(0)
    return pd.DataFrame({
        "seed": seed,
        "generation": cells.index,
        "folder": folderInfo.folderName,
        "archiveName": archive,
        "environment": env,
        "order": folderInfo.order,
        "type": folderInfo.typeStr,
        "QDScore": cells.clip(lower=0).sum(axis=1).values,
        "coverage": (cells != 0).sum(axis=1).values / archiveSizes[env],
        "Gen": cells.index,
        "legendName": legendNames[folderInfo.folderName, archive],
    })


def readArchive(folderInfo, env, seed, archive, keepCells):
    """Return the QD-Scores, the cells (as CSV text, if asked) and the error of one archive."""
    try:
        cells = readCells(folderInfo, env, seed, archive)
        qdScores = computeQDScores(cells, folderInfo, env, seed, archive)
        if not keepCells:
            return qdScores, None, None

        cells = cells.reset_index()
        for i, (name, value) in enumerate([
            ("environment", env), ("seed", seed), ("folder", folderInfo.folderName),
            ("archiveName", archive), ("order", folderInfo.order), ("type", folderInfo.typeStr),
        ]):
            cells.insert(i, name, value)
        return qdScores, cells.to_csv(index=False, header=False, lineterminator="\n"), None
    except Exception as error:
        return None, None, f"{env}/{folderInfo.folderName}, {archive}, seed {seed}: {error!r}"


if __name__ == "__main__":
    parser = createParser("Create dataQDScores.csv from the archive logs.")
    parser.add_argument("--cells", action="store_true", help="also create dataArchiveCells.csv (about 520 MB)")
    args = parser.parse_args()
    output = readOutputFolder(args)

    results = Parallel(n_jobs=-1, verbose=5)(
        delayed(readArchive)(*run, archive, args.cells) for run in listRuns() for archive in run[0].archives
    )
    stopIfErrors([error for _, _, error in results if error])

    pd.concat([qdScores for qdScores, _, _ in results]).to_csv(output / "dataQDScores.csv", index=False)

    if args.cells:
        # The number of cells depends on the environment: the header uses the largest one
        header = ["environment", "seed", "folder", "archiveName", "order", "type", "generation"]
        header += [str(cell) for cell in range(max(archiveSizes.values()))]
        with open(output / "dataArchiveCells.csv", "w") as file:
            file.write(",".join(header) + "\n")
            for _, cells, _ in results:
                file.write(cells)

    print(f"{len(results)} archives")
