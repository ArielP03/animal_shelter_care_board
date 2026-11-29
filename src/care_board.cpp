#include "care_board.h"

#include <iostream>
#include <stdexcept>
#include <utility>
#include <fstream>
#include <iomanip>


std::vector<CareTask> makeTasks(const std::vector<CareInstruction>& instructions,
                                const std::string& category) {
    std::vector<CareTask> tasks;
    tasks.reserve(instructions.size());

    for (const CareInstruction& instruction : instructions) {
        tasks.push_back(
            {category, instruction.taskName, instruction.details, false});
    }

    return tasks;
}


std::vector<CareTask> DogCarePlan::generateDailyTasks(
    const std::vector<CareInstruction>& instructions) const {
    return makeTasks(instructions, "Dog care");
}

std::vector<CareTask> CatCarePlan::generateDailyTasks(
    const std::vector<CareInstruction>& instructions) const {
    return makeTasks(instructions, "Cat care");
}

AnimalRecord::AnimalRecord(std::string id, std::string name,
                           std::string species,
                           std::unique_ptr<CarePlan> carePlan,
                           std::vector<CareInstruction> careInstructions)
    : id_(std::move(id)),
      name_(std::move(name)),
      species_(std::move(species)),
      carePlan_(std::move(carePlan)),
      careInstructions_(std::move(careInstructions)) {
    if (!carePlan_) {
        throw std::invalid_argument("An animal must have a care plan.");
    }
}

const std::string& AnimalRecord::id() const {
    return id_;
}

const std::string& AnimalRecord::name() const {
    return name_;
}

const std::string& AnimalRecord::species() const {
    return species_;
}

const std::vector<CareTask>& AnimalRecord::dailyTasks() const {
    return dailyTasks_;
}

void AnimalRecord::generateDailyChecklist() {
    dailyTasks_ = carePlan_->generateDailyTasks(careInstructions_);
}

void AnimalRecord::markTaskComplete(std::size_t taskIndex) {
    if (taskIndex >= dailyTasks_.size()) {
        throw std::out_of_range("Care task index is out of range.");
    }
    dailyTasks_[taskIndex].completed = true;
}

void CareBoard::registerAnimal(AnimalRecord animal) {
    if (animal.id().empty()) {
        throw std::invalid_argument("Animal ID cannot be empty.");
    }
    if (animal.name().empty()) {
        throw std::invalid_argument("Animal name cannot be empty.");
    }
    for (const AnimalRecord& existing : animals_) {
        if (existing.id() == animal.id()) {
            throw std::invalid_argument("Animal IDs must be unique.");
        }
    }
    animals_.push_back(std::move(animal));
}

void CareBoard::generateDailyChecklists() {
    for (AnimalRecord& animal : animals_) {
        animal.generateDailyChecklist();
    }
}

void CareBoard::markTaskComplete(const std::string& animalId,
                                 std::size_t taskIndex) {
    for (AnimalRecord& animal : animals_) {
        if (animal.id() == animalId) {
            animal.markTaskComplete(taskIndex);
            return;
        }
    }
    throw std::invalid_argument("Animal ID was not found.");
}

const std::vector<AnimalRecord>& CareBoard::animals() const {
    return animals_;
}

void CareBoard::printDailyChecklists() const {
    std::cout << "Daily care checklists\n";
    for (const AnimalRecord& animal : animals_) {
        std::cout << animal.name() << " (" << animal.id() << ", "
                  << animal.species() << ")\n";
        for (std::size_t index = 0; index < animal.dailyTasks().size(); ++index) {
            const CareTask& task = animal.dailyTasks()[index];
            std::cout << "  " << (index + 1) << ". ["
                      << (task.completed ? 'x' : ' ') << "] "
                      << task.category << " - " << task.taskName << ": "
                      << task.details << '\n';
        }
    }
}

void CareBoard::printUnfinishedCare() const {
    std::cout << "Unfinished care\n";
    bool foundUnfinishedTask = false;

    for (const AnimalRecord& animal : animals_) {
        for (const CareTask& task : animal.dailyTasks()) {
            if (!task.completed) {
                std::cout << "  " << animal.name() << " (" << animal.id()
                          << "): " << task.taskName << '\n';
                foundUnfinishedTask = true;
            }
        }
    }

    if (!foundUnfinishedTask) {
        std::cout << "  None\n";
    }
}

namespace {
    // Check that the next file label is the expected one.
    void expectToken(std::istream& input, const std::string& expected) {
        std::string token;

        if (!(input >> token) || token != expected) {
            throw std::runtime_error(
                "Invalid or incomplete care-board file.");
        }
    }

    // Read a nonnegative number with a reasonable limit.
    std::size_t readCount(std::istream& input, long long maximum = 10000) {
        long long value = 0;

        if (!(input >> value) || value < 0 || value > maximum) {
            throw std::runtime_error(
                "Invalid number in care-board file.");
        }

        return static_cast<std::size_t>(value);
    }

    // Read text saved using std::quoted.
    std::string readText(std::istream& input) {
        input >> std::ws;
        std::string value;

        if (input.peek() != '"' || !(input >> std::quoted(value))) {
            throw std::runtime_error(
                "Invalid text in care-board file.");
        }

        return value;
    }
}

void CareBoard::saveToFile(const std::filesystem::path& path) const {
    std::ofstream output(path);

    if (!output) {
        throw std::runtime_error("Could not open the file for saving.");
    }

    // File header identifies our format and version.
    output << "SHELTER_CARE_BOARD 1\n";
    output << "ANIMALS " << animals_.size() << '\n';

    for (const AnimalRecord& animal : animals_) {
        output << "ANIMAL "
            << std::quoted(animal.id_) << ' '
            << std::quoted(animal.name_) << ' '
            << std::quoted(animal.species_) << '\n';

        // Save the instructions used to generate tasks.
        output << "INSTRUCTIONS "
            << animal.careInstructions_.size() << '\n';

        for (const CareInstruction& instruction : animal.careInstructions_) {
            output << std::quoted(instruction.taskName) << ' '
                << std::quoted(instruction.details) << '\n';
        }

        // Save generated tasks and their completion status.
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

void CareBoard::loadFromFile(const std::filesystem::path& path) {
    std::ifstream input(path);

    if (!input) {
        throw std::runtime_error("Could not open the file for loading.");
    }

    // Reject unreadable or unusually large files.
    input.seekg(0, std::ios::end);
    const auto size = input.tellg();

    if (size < 0 || size > 16 * 1024 * 1024) {
        throw std::runtime_error(
            "Care-board file is unreadable or too large.");
    }

    input.seekg(0);

    expectToken(input, "SHELTER_CARE_BOARD");

    if (readCount(input, 1) != 1) {
        throw std::runtime_error("Unsupported care-board file version.");
    }

    expectToken(input, "ANIMALS");
    const std::size_t animalCount = readCount(input);

    // Keep current records unchanged while checking the file.
    CareBoard loadedBoard;

    for (std::size_t i = 0; i < animalCount; ++i) {
        expectToken(input, "ANIMAL");

        const std::string id = readText(input);
        const std::string name = readText(input);
        const std::string species = readText(input);

        std::unique_ptr<CarePlan> plan;

        if (species == "dog" || species == "Dog") {
            plan = std::make_unique<DogCarePlan>();
        }
        else if (species == "cat" || species == "Cat") {
            plan = std::make_unique<CatCarePlan>();
        }
        else {
            throw std::runtime_error(
                "File contains an unsupported species.");
        }

        expectToken(input, "INSTRUCTIONS");
        const std::size_t instructionCount = readCount(input);

        std::vector<CareInstruction> instructions;

        for (std::size_t j = 0; j < instructionCount; ++j) {
            const std::string taskName = readText(input);
            const std::string details = readText(input);

            if (taskName.empty()) {
                throw std::runtime_error(
                    "File contains an empty task name.");
            }

            instructions.push_back({ taskName, details });
        }

        AnimalRecord animal(
            id, name, species, std::move(plan),
            std::move(instructions));

        expectToken(input, "TASKS");
        const std::size_t taskCount = readCount(input);

        // Zero tasks is allowed before checklist generation.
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

        // Reuse existing checks for empty or duplicate IDs.
        loadedBoard.registerAnimal(std::move(animal));
    }

    expectToken(input, "END_BOARD");
    input >> std::ws;

    if (input.bad() ||
        input.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error(
            "Unexpected data at the end of the file.");
    }

    // Replace records only after the entire file passes.
    animals_.swap(loadedBoard.animals_);
}