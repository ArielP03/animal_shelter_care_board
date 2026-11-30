#include "care_board.h"
// File saving and loading
#include "care_board_file_store.h"
// Reusable search function
#include "find_by.h"

#include <iostream>
#include <stdexcept>
#include <utility>
#include <fstream>
#include <iomanip>

// Turns care instructions into unfinished checklist tasks
std::vector<CareTask> makeTasks(const std::vector<CareInstruction>& instructions,
                                const std::string& category) {
    std::vector<CareTask> tasks;
    // Makes room for the tasks before adding them
    tasks.reserve(instructions.size());

    for (const CareInstruction& instruction : instructions) {
        tasks.push_back(
            {category, instruction.taskName, instruction.details, false});
    }

    return tasks;
}

// Dog version of the CarePlan function
std::vector<CareTask> DogCarePlan::generateDailyTasks(
    const std::vector<CareInstruction>& instructions) const {
    return makeTasks(instructions, "Dog care");
}

// Cat version of the CarePlan function
std::vector<CareTask> CatCarePlan::generateDailyTasks(
    const std::vector<CareInstruction>& instructions) const {
    return makeTasks(instructions, "Cat care");
}

// Creates the animal and moves the supplied data into its members
AnimalRecord::AnimalRecord(std::string id, std::string name,
                           std::string species,
                           std::unique_ptr<CarePlan> carePlan,
                           std::vector<CareInstruction> careInstructions)
    : id_(std::move(id)),
      name_(std::move(name)),
      species_(std::move(species)),
      carePlan_(std::move(carePlan)),
      careInstructions_(std::move(careInstructions)) {
    // Throws an exception if there is no care plan
    if (!carePlan_) {
        throw std::invalid_argument("An animal must have a care plan.");
    }
}

// Getters provide read-only access to the animal's data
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
    // Keeps a copy of the old tasks and their completion status
    const std::vector<CareTask> previousTasks = dailyTasks_;
    // Polymorphism - calls the dog or cat version through a base pointer
    std::vector<CareTask> newTasks =
        carePlan_->generateDailyTasks(careInstructions_);

    for (CareTask& task : newTasks) {
        // Finds an old task with the same category/name/details - lambda describes what counts as a match
        const CareTask* previous = findBy(previousTasks,
            [&task](const CareTask& candidate) {
                return candidate.category == task.category &&
                       candidate.taskName == task.taskName &&
                       candidate.details == task.details;
            });
        // A matching task keeps its previous completion status
        if (previous != nullptr) {
            task.completed = previous->completed;
        }
    }
    // Replaces the checklist with the updated tasks
    dailyTasks_ = std::move(newTasks);
}

// Completes a task by its position, starting at 0
void AnimalRecord::markTaskComplete(std::size_t taskIndex) {
    // Checks the index before changing any data
    if (taskIndex >= dailyTasks_.size()) {
        throw std::out_of_range("Care task index is out of range.");
    }
    dailyTasks_[taskIndex].completed = true;
}

// Overload - completes a task by its name
void AnimalRecord::markTaskComplete(const std::string& taskName) {
    // Searches for a task with the supplied name - lambda describes what counts as a match
    CareTask* task = findBy(dailyTasks_,
        [&taskName](const CareTask& candidate) {
            return candidate.taskName == taskName;
        });
    // Nullptr means no matching task was found
    if (task == nullptr) {
        throw std::invalid_argument("Care task was not found.");
    }
    // Updates the task through its pointer
    task->completed = true;
}

void CareBoard::registerAnimal(AnimalRecord animal) {
    // Throws an exception if information is missing
    if (animal.id().empty()) {
        throw std::invalid_argument("Animal ID cannot be empty.");
    }
    if (animal.name().empty()) {
        throw std::invalid_argument("Animal name cannot be empty.");
    }
	// Throws an exception if the ID is already in use
    for (const AnimalRecord& existing : animals_) {
        if (existing.id() == animal.id()) {
            throw std::invalid_argument("Animal IDs must be unique.");
        }
    }
	// Adds the animal only after all checks pass - moves the animal into vector
    animals_.push_back(std::move(animal));
}

// Generates a checklist for each animal
void CareBoard::generateDailyChecklists() {
    for (AnimalRecord& animal : animals_) {
        animal.generateDailyChecklist();
    }
}

// Finds the animal, then completes its task by index
void CareBoard::markTaskComplete(const std::string& animalId,
                                 std::size_t taskIndex) {
    for (AnimalRecord& animal : animals_) {
        if (animal.id() == animalId) {
            animal.markTaskComplete(taskIndex);
            return; // Stops after updating the matching animal
        }
    }
    throw std::invalid_argument("Animal ID was not found.");
}

// Overload - finds the animal, then completes its task by name
void CareBoard::markTaskComplete(const std::string& animalId,
                                 const std::string& taskName) {
	// Uses the reusable search function with AnimalRecord objects and a lambda to find the matching ID
    AnimalRecord* animal = findBy(animals_,
        [&animalId](const AnimalRecord& candidate) {
            return candidate.id() == animalId;
        });
    if (animal == nullptr) {
        throw std::invalid_argument("Animal ID was not found.");
    }
    animal->markTaskComplete(taskName);
}

// Lets other code read the animal list without copying or changing it
const std::vector<AnimalRecord>& CareBoard::animals() const {
    return animals_;
}

// Prints every animal and its checklist to the console
void CareBoard::printDailyChecklists() const {
    std::cout << "Daily care checklists\n";
    for (const AnimalRecord& animal : animals_) {
        std::cout << animal.name() << " (" << animal.id() << ", "
                  << animal.species() << ")\n";
        for (std::size_t index = 0; index < animal.dailyTasks().size(); ++index) {
            const CareTask& task = animal.dailyTasks()[index];
			// Shows the task numbers starting at 1, and shows an x for completed tasks
            std::cout << "  " << (index + 1) << ". ["
                      << (task.completed ? 'x' : ' ') << "] "
                      << task.category << " - " << task.taskName << ": "
                      << task.details << '\n';
        }
    }
}

// Prints only unfinished tasks to the console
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

	// Shows None if no unfinished tasks were found
    if (!foundUnfinishedTask) {
        std::cout << "  None\n";
    }
}

// Passes this board and the file path to the saving code
void CareBoard::saveToFile(const std::filesystem::path& path) const {
    CareBoardFileStore::save(*this, path);
}

// Passes this board and the file path to the loading code (*this = current CareBoard project)
void CareBoard::loadFromFile(const std::filesystem::path& path) {
    CareBoardFileStore::load(*this, path);
}