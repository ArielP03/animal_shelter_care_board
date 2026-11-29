#include "care_board_file_store.h"

#include "care_board.h"

#include <fstream>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
void expectToken(std::istream& input, const std::string& expected) {
    std::string token;
    if (!(input >> token) || token != expected) {
        throw std::runtime_error("Invalid or incomplete care-board file.");
    }
}

std::size_t readCount(std::istream& input, long long maximum = 10000) {
    long long value = 0;
    if (!(input >> value) || value < 0 || value > maximum) {
        throw std::runtime_error("Invalid number in care-board file.");
    }
    return static_cast<std::size_t>(value);
}

std::string readText(std::istream& input) {
    input >> std::ws;
    std::string value;
    if (input.peek() != '"' || !(input >> std::quoted(value))) {
        throw std::runtime_error("Invalid text in care-board file.");
    }
    return value;
}
}

void CareBoardFileStore::save(const CareBoard& board,
                              const std::filesystem::path& path) {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Could not open the file for saving.");
    }

    output << "SHELTER_CARE_BOARD 1\n";
    output << "ANIMALS " << board.animals_.size() << '\n';

    for (const AnimalRecord& animal : board.animals_) {
        output << "ANIMAL "
               << std::quoted(animal.id_) << ' '
               << std::quoted(animal.name_) << ' '
               << std::quoted(animal.species_) << '\n';

        output << "INSTRUCTIONS "
               << animal.careInstructions_.size() << '\n';
        for (const CareInstruction& instruction : animal.careInstructions_) {
            output << std::quoted(instruction.taskName) << ' '
                   << std::quoted(instruction.details) << '\n';
        }

        output << "TASKS " << animal.dailyTasks_.size() << '\n';
        for (const CareTask& task : animal.dailyTasks_) {
            output << std::quoted(task.category) << ' '
                   << std::quoted(task.taskName) << ' '
                   << std::quoted(task.details) << ' '
                   << (task.completed ? 1 : 0) << '\n';
        }
        output << "END_ANIMAL\n";
    }

    output << "END_BOARD\n";
    output.close();
    if (!output) {
        throw std::runtime_error("Could not finish saving the file.");
    }
}

void CareBoardFileStore::load(CareBoard& board,
                              const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open the file for loading.");
    }

    input.seekg(0, std::ios::end);
    const auto size = input.tellg();
    if (size < 0 || size > 16 * 1024 * 1024) {
        throw std::runtime_error("Care-board file is unreadable or too large.");
    }
    input.seekg(0);

    expectToken(input, "SHELTER_CARE_BOARD");
    if (readCount(input, 1) != 1) {
        throw std::runtime_error("Unsupported care-board file version.");
    }

    expectToken(input, "ANIMALS");
    const std::size_t animalCount = readCount(input);
    CareBoard loadedBoard;

    for (std::size_t i = 0; i < animalCount; ++i) {
        expectToken(input, "ANIMAL");
        const std::string id = readText(input);
        const std::string name = readText(input);
        const std::string species = readText(input);

        std::unique_ptr<CarePlan> plan;
        if (species == "dog" || species == "Dog") {
            plan = std::make_unique<DogCarePlan>();
        } else if (species == "cat" || species == "Cat") {
            plan = std::make_unique<CatCarePlan>();
        } else {
            throw std::runtime_error("File contains an unsupported species.");
        }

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

        AnimalRecord animal(id, name, species, std::move(plan),
                            std::move(instructions));

        expectToken(input, "TASKS");
        const std::size_t taskCount = readCount(input);
        if (taskCount != 0) {
            animal.generateDailyChecklist();
            if (taskCount != animal.dailyTasks_.size()) {
                throw std::runtime_error(
                    "File task count does not match instructions.");
            }
        }

        for (std::size_t j = 0; j < taskCount; ++j) {
            const std::string category = readText(input);
            const std::string taskName = readText(input);
            const std::string details = readText(input);
            const bool completed = readCount(input, 1) == 1;
            CareTask& task = animal.dailyTasks_[j];

            if (category != task.category ||
                taskName != task.taskName ||
                details != task.details) {
                throw std::runtime_error(
                    "File task does not match its care plan.");
            }
            task.completed = completed;
        }

        expectToken(input, "END_ANIMAL");
        loadedBoard.registerAnimal(std::move(animal));
    }

    expectToken(input, "END_BOARD");
    input >> std::ws;
    if (input.bad() ||
        input.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error("Unexpected data at the end of the file.");
    }

    board.animals_.swap(loadedBoard.animals_);
}
