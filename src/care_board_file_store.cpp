#include "care_board_file_store.h"

#include "care_board.h"

#include <fstream>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// These helper functions are only used in this file - 
// placed in unnamed namespace to avoid name conflicts in other files
namespace {
// Checks that the next file label is correct
void expectToken(std::istream& input, const std::string& expected) {
    std::string token;
    if (!(input >> token) || token != expected) {
        throw std::runtime_error("Invalid or incomplete care-board file.");
    }
}

// Reads a whole number between 0 and the allowed maximum
std::size_t readCount(std::istream& input, long long maximum = 10000) {
    long long value = 0;
    if (!(input >> value) || value < 0 || value > maximum) {
        throw std::runtime_error("Invalid number in care-board file.");
    }
    return static_cast<std::size_t>(value);
}

// Reads text surrounded by quotes
std::string readText(std::istream& input) {
    input >> std::ws;
    std::string value;
    if (input.peek() != '"' || !(input >> std::quoted(value))) {
        throw std::runtime_error("Invalid text in care-board file.");
    }
    return value;
}
}

// Saves the board's animals, instructions, and tasks
void CareBoardFileStore::save(const CareBoard& board,
                              const std::filesystem::path& path) {
    // Opens the file for writing
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Could not open the file for saving.");
    }

    // Writes the file format, version, and animal count
    output << "SHELTER_CARE_BOARD 1\n";
    output << "ANIMALS " << board.animals_.size() << '\n';

    for (const AnimalRecord& animal : board.animals_) {
        // Quoted text supports spaces and quotes
        output << "ANIMAL "
               << std::quoted(animal.id_) << ' '
               << std::quoted(animal.name_) << ' '
               << std::quoted(animal.species_) << '\n';
        // Saves the animal's care instructions
        output << "INSTRUCTIONS "
               << animal.careInstructions_.size() << '\n';
        for (const CareInstruction& instruction : animal.careInstructions_) {
            output << std::quoted(instruction.taskName) << ' '
                   << std::quoted(instruction.details) << '\n';
        }

        // Saves generated tasks and their completion status
        output << "TASKS " << animal.dailyTasks_.size() << '\n';
        for (const CareTask& task : animal.dailyTasks_) {
            output << std::quoted(task.category) << ' '
                   << std::quoted(task.taskName) << ' '
                   << std::quoted(task.details) << ' '
                   << (task.completed ? 1 : 0) << '\n';
        }
        // Marks the end of this animal's data
        output << "END_ANIMAL\n";
    }

    output << "END_BOARD\n";
    output.close();
    // Checks whether writing or closing failed
    if (!output) {
        throw std::runtime_error("Could not finish saving the file.");
    }
}

// Loads and checks the file data before replacing the current records
void CareBoardFileStore::load(CareBoard& board,
                              const std::filesystem::path& path) {
    // Opens the file for reading
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open the file for loading.");
    }
	// Checks the file size and rejects files over 16MB or with a negative size (error)
    input.seekg(0, std::ios::end);
    const auto size = input.tellg();
    if (size < 0 || size > 16 * 1024 * 1024) {
        throw std::runtime_error("Care-board file is unreadable or too large.");
    }
    // Returns to the beginning of the file
    input.seekg(0);

    // Checks the file format and supported version
    expectToken(input, "SHELTER_CARE_BOARD");
    if (readCount(input, 1) != 1) {
        throw std::runtime_error("Unsupported care-board file version.");
    }

    expectToken(input, "ANIMALS");
    const std::size_t animalCount = readCount(input);
    // Temporary board keeps current records safe while loading
    CareBoard loadedBoard;

    for (std::size_t i = 0; i < animalCount; ++i) {
        // Reads one animal's info
        expectToken(input, "ANIMAL");
        const std::string id = readText(input);
        const std::string name = readText(input);
        const std::string species = readText(input);

        // Recreates the correct care-plan object
        std::unique_ptr<CarePlan> plan;
        if (species == "dog" || species == "Dog") {
            plan = std::make_unique<DogCarePlan>();
        } else if (species == "cat" || species == "Cat") {
            plan = std::make_unique<CatCarePlan>();
        } else {
            throw std::runtime_error("File contains an unsupported species.");
        }

        // Reads the care instructions
        expectToken(input, "INSTRUCTIONS");
        const std::size_t instructionCount = readCount(input);
        std::vector<CareInstruction> instructions;
        instructions.reserve(instructionCount);

        for (std::size_t j = 0; j < instructionCount; ++j) {
            const std::string taskName = readText(input);
            const std::string details = readText(input);
            if (taskName.empty()) {
                throw std::runtime_error("File contains an empty task name.");
            }
            instructions.push_back({taskName, details});
        }

        // Creates the animal and transfers ownership of its plan
        AnimalRecord animal(id, name, species, std::move(plan),
                            std::move(instructions));

        expectToken(input, "TASKS");
        const std::size_t taskCount = readCount(input);
        // Recreates tasks if the file contains a generated checklist
        if (taskCount != 0) {
            animal.generateDailyChecklist();
            // Checks that the number of saved tasks matches
            if (taskCount != animal.dailyTasks_.size()) {
                throw std::runtime_error(
                    "File task count does not match instructions.");
            }
        }

        for (std::size_t j = 0; j < taskCount; ++j) {
            // Reads a saved task - completion must be 0 or 1
            const std::string category = readText(input);
            const std::string taskName = readText(input);
            const std::string details = readText(input);
            const bool completed = readCount(input, 1) == 1;
            CareTask& task = animal.dailyTasks_[j];

            // Rejects saved tasks that differ from the generated tasks
            if (category != task.category ||
                taskName != task.taskName ||
                details != task.details) {
                throw std::runtime_error(
                    "File task does not match its care plan.");
            }
            // Restores whether the task was completed
            task.completed = completed;
        }

        expectToken(input, "END_ANIMAL");
        // Registration also checks names, IDs, and dupe IDs
        loadedBoard.registerAnimal(std::move(animal));
    }

    // Rejects unexpected content after the board's ending label
    expectToken(input, "END_BOARD");
    input >> std::ws;
    if (input.bad() ||
        input.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error("Unexpected data at the end of the file.");
    }

    // Replaces current records only after every check passes - the temp board now holds old records
    board.animals_.swap(loadedBoard.animals_);
    // When loadedBoard is destroyed, its old records are cleaned up
}
