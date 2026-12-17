#include <iostream>
#include <numeric>
#include <thread>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <inttypes.h>
#include <getopt.h>
#define _USE_MATH_DEFINES // To get M_PI
#include <math.h>
#include <filesystem>

#include "mujocoEnvironment/mujocoWrappers.h"
#include "instructions.h"
#include "descriptors.h"

void printUsage(const char* programName) {
    std::cout
        << "Usage: " << programName << " [options]\n\n"
        << "Options:\n"
        << "  -s <seed>                 Random seed (default: 0)\n"
        << "  -p <jsonFile>             Parameter file (default: params_0.json)\n"
        << "  -l <folder>               Logs folder (default: logs)\n"
        << "  -u <useCase>              MuJoCo use case (default: 'hopper')\n"
        << "  -x <xmlFile>              MuJoCo XML file (default: 'mujoco_models/<usecase>.xml'\n"
        << "  -t <nbThreads>            Number of threads (default: value of the parameter file)\n"
        << "  -g <saveAllGenDotFiles>   Save all generation DOT files, can be expensive for memory on long trainings (1 or 0, default: 1)\n"
        << "  -d <descriptorTypeStr>    Descriptor types: 'ActionValues', 'NbInstr', 'FeetContact' (default: '', is tournament selection).\nMultiple can be used if separated by commas like 'ActionValues,NbInstr'\n"
        << "  -r <reproduceResults>     Reproduce TELO results: overrides nbActionEdgeInit, nbGenerations and stepValidation of the parameter file (1 or 0, default: 1)\n"
        << "  --cvt <useCVT>            Use CVT Map-Elites (1 or 0, default: 1)\n"
        << "  --scvt <sizeCVT>          CVT archive size (default: 1000, or 3000 for ant and 5000 for humanoid when reproducing TELO results)\n"
        << "  --neighbors <nbNeighbors> Number of neighbors allowed when using NoveltySearch with/without Local Competition (default: 10)\n"
        << "  -a <archiveValues>        Archive values if not using CVT\n"
        << "  -h, --help                Display this help message\n";
}

void exportIndividual(const TPG::TPGVertex* vertex,
                      const std::string& basePathDots,
                      const std::string& basePathStats,
                      const size_t index,
                      uint64_t seed,
                      int indexParam,
                      const std::string& usecase,
                      std::shared_ptr<TPG::TPGGraph> graph,
                      File::TPGGraphDotExporter& dotExporter) {

    char dotFile[300];

    sprintf(dotFile, "%s/out_best_%zu.%" PRIu64 ".p%d.%s.dot",
            basePathDots.c_str(), index, seed, indexParam, usecase.c_str());
    dotExporter.setNewFilePath(dotFile);

    dotExporter.printSubGraph(vertex);

    TPG::PolicyStats ps;
    ps.setEnvironment(graph->getEnvironment());
    ps.analyzePolicy(vertex);

    char statsFile[300];
    sprintf(statsFile, "%s/out_best_stats_%zu.%" PRIu64 ".p%d.%s.md",
            basePathStats.c_str(), index, seed, indexParam, usecase.c_str());
    std::ofstream statsOut(statsFile);
    statsOut << ps;
    statsOut.close();
}

std::vector<size_t> parseAndFillArchiveValues(const std::string& archiveValuesStr) {
    std::vector<size_t> archiveValues;
    std::istringstream iss(archiveValuesStr);
    std::string segment;

    while (std::getline(iss, segment, '-')) {
        // Check integer
        bool isInteger = true;
        for (char c : segment) {
            if (!std::isdigit(c)) {
                isInteger = false;
                break;
            }
        }

        if (isInteger) {
            archiveValues.push_back(std::stoi(segment));
        } else {
            throw std::runtime_error("Berk type");
        }
    }

    return archiveValues;
}

void initializeArchiveParams(std::vector<std::string>& archiveDots,
                             std::vector<std::string>& archiveStats,
                             std::vector<std::shared_ptr<Selector::MapElites::MapElitesDescriptor>>& descriptors,
                             std::string descriptorTypeStr,
                             std::string logsFolder)
{

	if (descriptorTypeStr.empty()) {
		return;
	}

	std::istringstream iss(descriptorTypeStr);
    std::string token;

    while (std::getline(iss, token, ',')) {
        // Remove space if any
        token.erase(std::remove_if(token.begin(), token.end(), ::isspace), token.end());

        // Convert
		if(token == "ActionValues"){
        	descriptors.push_back(std::make_shared<Selector::MapElites::DefaultDescriptors::ActionValues>());
		} else if (token == "FeetContact"){
        	descriptors.push_back(std::make_shared<Selector::MapElites::CustomDescriptors::FeetContact>());
		} else if (token == "NbInstr"){
        	descriptors.push_back(std::make_shared<Selector::MapElites::CustomDescriptors::NbInstr>());
		} else {
			throw std::runtime_error("Descriptor type not found, available are 'ActionValues', 'FeetContact', 'NbInstr'");
		}

        std::string dotPath  = logsFolder + "/archiveDots_"  + token;
        std::string statPath = logsFolder + "/archiveStats_" + token;

        archiveDots.push_back(dotPath);
        archiveStats.push_back(statPath);

		if (!std::filesystem::exists(dotPath)) {
			std::filesystem::create_directory(dotPath);
		}
		if (!std::filesystem::exists(statPath)) {
			std::filesystem::create_directory(statPath);
		}
    }

}



int main(int argc, char ** argv) {

    char option;
    uint64_t seed = 0;
    char paramFile[1500];
	char logsFolder[150];
	char xmlFile[150];
	char usecase[150];
	bool saveAllGenerationsDots = true;
	bool useCVT = true;
	bool reproducingTeloResults = true;

	std::string archiveValuesStr = "";
	std::string descriptorTypeStr = "None";
	size_t sizeCVT = 1000;
	bool isSizeCVTGiven = false;
	size_t nbNeighborsNovelty = 10;
	size_t nbThreads = 0; // 0: use the value of the parameter file

	static struct option long_options[] = {
		{"cvt",      required_argument, 0,  6 },
		{"scvt",      required_argument, 0,  7 },
		{"help",      no_argument, 0,  8 },
		{"neighbors",      required_argument, 0,  9 },
		{0, 0, 0, 0}
	};

    strcpy(logsFolder, "logs");
	strcpy(paramFile, "params_0.json");
	strcpy(usecase, "hopper");
    strcpy(xmlFile, "none");
	int long_index = 0;
	while((option = getopt_long(argc, argv, "s:p:l:u:x:a:g:d:r:t:h", long_options, &long_index)) != -1){
		switch (option) {
			case 's': seed= atoi(optarg); break;
			case 'p': strcpy(paramFile, optarg); break;
			case 'l': strcpy(logsFolder, optarg); break;
			case 'u': strcpy(usecase, optarg); break;
			case 'x': strcpy(xmlFile, optarg); break;
			case 'a': archiveValuesStr = optarg; break;
			case 'g': saveAllGenerationsDots = atoi(optarg); break;
			case 'd': descriptorTypeStr = optarg; break;
			case 'r': reproducingTeloResults = atoi(optarg); break;
			case 't': nbThreads = atoi(optarg); break;
			case 'h': printUsage(argv[0]); return 0;
			case 6: useCVT = atoi(optarg); break;                 // --cvt
			case 7: sizeCVT = atoi(optarg); isSizeCVTGiven = true; break; // --scvt
			case 8: printUsage(argv[0]); return 0;                // --help
			case 9: nbNeighborsNovelty = atoi(optarg); break;     // --neighbors
			default:
                std::cerr
                    << "Error: invalid command-line option.\n\n";
				printUsage(argv[0]);
				exit(1);
		}
	}
	if(strcmp(xmlFile, "none") == 0){
    	snprintf(xmlFile, sizeof(xmlFile), "mujoco_models/%s.xml", usecase);
	}

	char dotGen[160];
	snprintf(dotGen, sizeof(dotGen), "%s/dotFiles", logsFolder);

	// Create log folder if needed
	if (!std::filesystem::exists(logsFolder)) {
		std::filesystem::create_directory(logsFolder);
	}
	// Create dot per generation folder if needed
	if (!std::filesystem::exists(dotGen)) {
		std::filesystem::create_directory(dotGen);
	}
	char bestDot[160];
	snprintf(bestDot, sizeof(bestDot), "%s/bestDot", logsFolder);
	// Create dot per generation folder of the best agent if needed
	if (!std::filesystem::exists(bestDot)) {
		std::filesystem::create_directory(bestDot);
	}



    // Save the index of the parameter file.
    int indexParam = 0;
	std::string paramFileStr(paramFile);
	std::smatch match;
	std::regex re(R"((\d+)(?!.*\d))");

	if (std::regex_search(paramFileStr, match, re)) {
		indexParam = std::stoi(match[1]);
	} else {
		indexParam = 0;
	}


	// Create the instruction set for programs
	Instructions::Set set;
	fillInstructionSet(set);

	// Set the parameters for the learning process.
	// (Controls mutations probability, program lengths, and graph size
	// among other things)
	// Loads them from the file params.json
	Learn::LearningParameters params;
	File::ParametersParser::loadParametersFromJson(paramFile, params);
	if(nbThreads > 0) params.nbThreads = nbThreads;

	// Using a descriptor means using MAP-Elites, unless the parameter file asks for another mode (like NSLC)
	if(descriptorTypeStr != "" && descriptorTypeStr != "None" && params.selection._selectionMode == "tournament") {
		params.selection._selectionMode = "mapElites";
	}

	if(reproducingTeloResults) {
		const auto fileNbActionEdgeInit = params.mutation.tpg.nbActionEdgeInit;
		const auto fileNbGenerations = params.nbGenerations;
		const auto fileStepValidation = params.stepValidation;
		nbNeighborsNovelty = 20;

		if((strcmp(usecase, "hopper") == 0)) {
			params.mutation.tpg.nbActionEdgeInit = 3;
			params.nbGenerations = 2000;
			params.stepValidation = 50;
		} else if (strcmp(usecase, "half_cheetah") == 0 || strcmp(usecase, "walker2d") == 0) {
			params.mutation.tpg.nbActionEdgeInit = 6;
			params.nbGenerations = 2000;
			params.stepValidation = 50;
		} else if (strcmp(usecase, "ant") == 0) {
			params.mutation.tpg.nbActionEdgeInit = 8;
			params.nbGenerations = 5000;
			params.stepValidation = 100;
			if(!isSizeCVTGiven) sizeCVT = 3000;
		} else if (strcmp(usecase, "humanoid") == 0) {
			params.mutation.tpg.nbActionEdgeInit = 17;
			params.nbGenerations = 10000;
			params.stepValidation = 200;
			if(!isSizeCVTGiven) sizeCVT = 5000;
		}

		// Warn about each value of the parameter file that is not used
		auto warnOverride = [](const char* name, auto fileValue, auto usedValue) {
			if(fileValue != usedValue) {
				std::cout << "WARNING: " << name << " = " << fileValue << " in the parameter file is replaced by "
						  << usedValue << " to reproduce the TELO results (use -r 0 to keep the file value)" << std::endl;
			}
		};
		warnOverride("nbActionEdgeInit", fileNbActionEdgeInit, params.mutation.tpg.nbActionEdgeInit);
		warnOverride("nbGenerations", fileNbGenerations, params.nbGenerations);
		warnOverride("stepValidation", fileStepValidation, params.stepValidation);
	}

	// Export parameters before starting training.
	// These may differ from imported parameters because of LE or machine specific
	// settings such as thread count of number of actions.
	char jsonFilePath[200];  // Assurez-vous que ce soit assez grand pour contenir les deux parties concaténées.
	snprintf(jsonFilePath, sizeof(jsonFilePath), "%s/exported_params.%s.p%d.json", logsFolder, usecase, indexParam);
	File::ParametersParser::writeParametersToJson(jsonFilePath, params);




	// Instantiate the LearningEnvironment
	MujocoWrapper* mujocoLE = nullptr;
	if(strcmp(usecase, "humanoid") == 0){
		mujocoLE = new MujocoHumanoidWrapper(xmlFile);
	} else if (strcmp(usecase, "half_cheetah") == 0) {
		mujocoLE = new MujocoHalfCheetahWrapper(xmlFile);
	} else if (strcmp(usecase, "hopper") == 0) {
		mujocoLE = new MujocoHopperWrapper(xmlFile);
	} else if (strcmp(usecase, "walker2d") == 0) {
		mujocoLE = new MujocoWalker2DWrapper(xmlFile);
	} else if (strcmp(usecase, "inverted_double_pendulum") == 0) {
		mujocoLE = new MujocoDoublePendulumWrapper(xmlFile);
	} else if (strcmp(usecase, "reacher") == 0) {
		mujocoLE = new MujocoReacherWrapper(xmlFile);
	} else if (strcmp(usecase, "ant") == 0) {
		mujocoLE = new MujocoAntWrapper(xmlFile);
	} else {
		throw std::runtime_error("Use case not found, available are 'humanoid','half_cheetah','hopper','walker2d','inverted_double_pendulum','reacher','ant'");
	}

	


	// Instantiate and init the learning agent
	Learn::ParallelLearningAgent la(*mujocoLE, set, params);
	la.init(seed);


	
	std::vector<std::string> archiveDots;
	std::vector<std::string> archiveStats;
	

	// Creates descriptors
	std::vector<std::shared_ptr<Selector::MapElites::MapElitesDescriptor>> descriptors;
	std::vector<size_t> allArchiveValues;

	std::map<std::shared_ptr<const Selector::MapElites::MapElitesDescriptor>, std::shared_ptr<Selector::MapElites::MapElitesArchive>> archives;
	if(params.selection._selectionMode == "mapElites") {


		initializeArchiveParams(archiveDots, archiveStats, descriptors, descriptorTypeStr, std::string(logsFolder));
		if(!useCVT){
			allArchiveValues = parseAndFillArchiveValues(archiveValuesStr);
			if(descriptors.size() != allArchiveValues.size()){
				throw std::runtime_error("Difference between number of descriptors and number of archive values");
			}
		}

		std::shared_ptr<Selector::Selector> selector = la.getSelector();
		auto mapElitesSelector = std::dynamic_pointer_cast<Selector::MapElitesSelector>(selector);
		if(mapElitesSelector == nullptr){
			throw std::runtime_error("selector should be mapElites");
		}

		for(size_t idx = 0; idx < descriptors.size(); idx++) {
			descriptors[idx]->initDescriptor(*la.getTPGGraph(), *mujocoLE);
			if(useCVT){
				mapElitesSelector->addCvtArchiveFromDescriptor(sizeCVT, descriptors[idx], *mujocoLE, la.getRNG());
			} else {
				mapElitesSelector->addArchiveFromDescriptor(allArchiveValues[idx], descriptors[idx], *mujocoLE);
			}
		}
		archives = mapElitesSelector->getMapElitesArchives();
	}  else if (params.selection._selectionMode == "NSLC" || params.selection._selectionMode == "NoveltySearch") {


		initializeArchiveParams(archiveDots, archiveStats, descriptors, descriptorTypeStr, std::string(logsFolder));
		if(descriptors.size() > 1) {
			throw std::runtime_error("Novelty search allows only one descriptor");
		}
		archiveDots.clear();
		archiveStats.clear();

		std::shared_ptr<Selector::Selector> selector = la.getSelector();
		auto noveltySelector = std::dynamic_pointer_cast<Selector::NoveltySearch>(selector);
		if(noveltySelector == nullptr){
			throw std::runtime_error("selector should be noveltySelector (or NSLC)");
		}
		descriptors.at(0)->initDescriptor(*la.getTPGGraph(), *mujocoLE);
		noveltySelector->setNbNeighbors(nbNeighborsNovelty);
		noveltySelector->setDescriptor(descriptors.at(0));

	}

	std::cout << "LOGGING FOLDER " << logsFolder << std::endl;
    std::cout << "SELECTED SEED : " << seed << std::endl;
    std::cout << "SELECTED PARAMS FILE: " << paramFile << std::endl;


	
	std::cout << "SELECTION METHOD(S) :"<<std::endl;
	if(params.selection._selectionMode == "mapElites"){
		for(size_t idx = 0; idx < descriptors.size(); idx++){
			if(useCVT){
				
				std::cout<<" - CVT MAP ELITES with " << archives.begin()->second->getDimensions().second << " dimensions and a size " << sizeCVT << " for descriptor "<< descriptors[idx]->getName() << std::endl;
			} else {
				std::cout<<" - MAP ELITES";

				auto dims = archives.begin()->second->getDimensions();
				std::cout<<" with a "<<dims.first<<"-dimensional archive with "<<dims.second<<" dimensions resulting in size "<< (uint64_t)std::pow(dims.first, dims.second)<<std::endl;
			}
		}

	} else if(params.selection._selectionMode == "noveltySearch"){
		std::cout<<" - NoveltySearch-based selection with " << descriptors[0]->getName() << " descriptor" << std::endl;
	} else if(params.selection._selectionMode == "NSLC"){
		std::cout<<" - NoveltySearch with Local Competition (NSLC)-based selection with " << descriptors[0]->getName() << " descriptor" << std::endl;
	}  else if(params.selection._selectionMode == "tournament"){
		std::cout<<" - TOURNAMENT SELECTION"<<std::endl;
	} else {
		std::cout<<" - TRUNCATION SELECTION"<<std::endl;
	}
	std::cout << "START MUJOCO APPLICATION WITH ENVIRONMENT "<< usecase << std::endl;
	std::cout << "NUMBER OF THREADS " << params.nbThreads << std::endl;


	// Basic logger
	Log::LABasicLogger basicLogger(la);

    // Basic Logger
    char logPath[250];
	sprintf(logPath, "%s/out.%" PRIu64 ".p%d.%s.std", logsFolder, seed, indexParam, usecase);


    std::ofstream logStream;
    logStream.open(logPath);
    Log::LABasicLogger log(la, logStream);


	std::map<std::shared_ptr<Log::MapElitesArchiveLogger>, std::shared_ptr<std::ofstream>> loggerArchives;
	// Create the archive CSV file
	for(auto pair: archives){
		// Basic Logger
		char logArchive[250];
		sprintf(logArchive, "%s/archive_%s.%" PRIu64 ".p%d.%s.csv", logsFolder, pair.first->getName().c_str(), seed, indexParam, usecase);
		std::shared_ptr<std::ofstream> logArchiveStream = std::make_shared<std::ofstream>();
		logArchiveStream->open(logArchive);
		std::shared_ptr<Log::MapElitesArchiveLogger> loggerArchive = std::make_shared<Log::MapElitesArchiveLogger>(*pair.second, la, *logArchiveStream);
		loggerArchives.insert({loggerArchive, logArchiveStream});
	}



	// Create an exporter for all graphs
    char dotPath[400];
	if(saveAllGenerationsDots){
    	sprintf(dotPath, "%s/out_lastGen.%" PRIu64 ".0.p%d.%s.dot", dotGen, seed, indexParam, usecase);
	} else {
    	sprintf(dotPath, "%s/out_lastGen.%" PRIu64 ".p%d.%s.dot", dotGen, seed, indexParam, usecase);	
	}
	File::TPGGraphDotExporter dotExporter(dotPath, *la.getTPGGraph());

	// Logging best policy stat.
    char bestPolicyStatsPath[250];
    sprintf(bestPolicyStatsPath, "%s/bestPolicyStats.%" PRIu64 ".p%d.%s.md", logsFolder, seed, indexParam, usecase);
	std::ofstream stats;
	stats.open(bestPolicyStatsPath);
	Log::LAPolicyStatsLogger policyStatsLogger(la, stats);



	// Train for params.nbGenerations generations
	for (uint64_t i = 0; i < params.nbGenerations; i++) {

		char buff[250];
		if(saveAllGenerationsDots){
			sprintf(buff, "%s/out_lastGen.%" PRIu64 ".%" PRIu64 ".p%d.%s.dot", dotGen, i, seed, indexParam, usecase);
		} else {
			sprintf(buff, "%s/out_lastGen.%" PRIu64 ".p%d.%s.dot", dotGen, seed, indexParam, usecase);
		}
		dotExporter.setNewFilePath(buff);
		dotExporter.print();

		la.trainOneGeneration(i, i + 1 != params.nbGenerations);	

		if(i % params.stepValidation == 0 && params.doValidation){

			size_t idxArchive = 0;
			for(auto& pair: archives){
				size_t indexElem = 0;
				for (auto elem: pair.second->getAllArchive()) {
					if (elem.second != nullptr && la.getTPGGraph()->hasVertex(*elem.second)) {
						exportIndividual(elem.second, archiveDots.at(idxArchive), archiveStats.at(idxArchive), indexElem, seed, indexParam, usecase,
										la.getTPGGraph(), dotExporter);
					}
					indexElem++;
				}
				idxArchive++;
			}
		}
	}
	
	la.getTPGGraph()->clearProgramIntrons();

	if (!archives.empty()) {
		size_t idxArchive = 0;
		for(auto& pair: archives){
			size_t indexElem = 0;
			for (auto elem: pair.second->getAllArchive()) {
				if (elem.second != nullptr && la.getTPGGraph()->hasVertex(*elem.second)) {
					exportIndividual(elem.second, archiveDots.at(idxArchive), archiveStats.at(idxArchive), indexElem, seed, indexParam, usecase,
									la.getTPGGraph(), dotExporter);
				}
				indexElem++;
			}
			idxArchive++;
		}

	} else {
		la.getSelector()->keepBestPolicy();
		const auto* best = la.getSelector()->getBestRoot().first;
		size_t index = 0;
		exportIndividual(best, logsFolder, logsFolder, index, seed, indexParam, usecase,
						la.getTPGGraph(), dotExporter);
	}


	// cleanup
	for (unsigned int i = 0; i < set.getNbInstructions(); i++) {
		delete (&set.getInstruction(i));
	}

	return 0;
}