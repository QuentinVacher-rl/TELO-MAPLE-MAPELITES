"""Settings and functions shared by the extraction scripts."""
import argparse
from pathlib import Path

# Folder article_results
ARTICLE_RESULTS = Path(__file__).resolve().parent.parent
LOGS = ARTICLE_RESULTS / "articleLogs"

environments = ["hopper", "walker2d", "half_cheetah", "ant", "humanoid"]

archiveSizes = {
    "hopper": 1000,
    "walker2d": 1000,
    "half_cheetah": 1000,
    "ant": 3000,
    "humanoid": 5000,
}


class FolderInfo:
    """One experiment, stored in articleLogs/<environment>/<folderName>."""

    def __init__(self, folderName, nbSeeds, paramValue, order, archives=(), typeStr="Main"):
        self.folderName = folderName
        self.nbSeeds = nbSeeds        # Maximum number of seeds
        self.paramValue = paramValue  # Number after "p" in the file names
        self.order = order            # Position in the figures
        self.archives = archives      # Descriptors of the archives to read
        self.typeStr = typeStr

    def path(self, env):
        return LOGS / env / self.folderName

    def suffix(self, env, seed):
        """Part shared by the names of all the files of a run."""
        return f"{seed}.p{self.paramValue}.{env}"


folderInfos = [
    FolderInfo("TOURNAMENT_CLASSIC_HALF", 10, 0, 1, typeStr="Tournament"),
    FolderInfo("TOURNAMENT_CROSSOVER", 30, 2, 3),
    FolderInfo("MAP_ELITES_FEET_CONTACT", 10, 4, 7, ["FeetContact"]),
    FolderInfo("MAP_ELITES_ACTION_VALUES", 10, 4, 8, ["ActionValues"]),
    FolderInfo("MAP_ELITES_NB_INSTR", 10, 4, 9, ["NbInstr"]),
    FolderInfo("MAP_ELITES_ACTION_VALUES__NB_INSTR", 10, 4, 10, ["ActionValues", "NbInstr"]),
    FolderInfo("NOVELTY_FeetContact", 10, 0, 11),
    FolderInfo("NOVELTY_ActionValues", 10, 0, 12),
    FolderInfo("NOVELTY_NbInstr", 10, 0, 13),
    FolderInfo("MAP_ELITES_ACTION_VALUES_s1000", 10, 1, 7.5),
    FolderInfo("MAP_ELITES_ACTION_VALUES_s2000", 10, 1, 7.8),
    FolderInfo("MAP_ELITES_ACTION_VALUES_s10000", 10, 1, 16),
]


def listRuns():
    """List the (folderInfo, env, seed) of all the runs available in articleLogs.

    Some experiments were only made on some environments, or with fewer seeds.
    """
    return [
        (folderInfo, env, seed)
        for folderInfo in folderInfos
        for env in environments
        for seed in range(folderInfo.nbSeeds)
        if (folderInfo.path(env) / f"out.{folderInfo.suffix(env, seed)}.std").exists()
    ]


def createParser(description):
    """Create the command line options shared by the scripts."""
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("-o", "--output", type=Path, default=ARTICLE_RESULTS,
                        help="folder of the generated CSV files (default: article_results)")
    return parser


def readOutputFolder(args):
    """Return the folder where the CSV files are written, and create it if needed."""
    args.output.mkdir(parents=True, exist_ok=True)
    return args.output


def stopIfErrors(errors):
    """Stop before writing anything, so that incomplete logs never replace the CSV files."""
    if errors:
        for error in errors[:10]:
            print(" -", error)
        raise SystemExit(f"{len(errors)} error(s): nothing was written. "
                         "The complete logs of FullData.zip are needed, see the README.")
