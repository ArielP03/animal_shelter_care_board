// Include guard to prevent multiple inclusions of the header file
#ifndef CARE_BOARD_H
#define CARE_BOARD_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include <filesystem>

// Tells compiler this class exists, but is not defined yet
class CareBoardFileStore;

// Struct members are public by default
struct CareInstruction {
    std::string taskName;
    std::string details;
};

// Contains instructions for one care activity
struct CareTask {
    std::string category;
    std::string taskName;
    std::string details;
    // New tasks start unfinished unless another value is given
    bool completed = false;
};

// Abstract base class for care plans - not instantiable because it has a pure virtual function
class CarePlan {
public:
    // A virtual destructor allows a derived care plan to be destroyed through a care plan pointer
	virtual ~CarePlan() = default; // uses compiler-generated destructor
    // Pure virtual function - dervived classes must implement this function
    virtual std::vector<CareTask> generateDailyTasks(
        const std::vector<CareInstruction>& instructions) const = 0;
};

// Dog care plan - final prevents further inheritance
class DogCarePlan final : public CarePlan {
public:
    // Provides the dog's version of the base function
    std::vector<CareTask> generateDailyTasks(
        const std::vector<CareInstruction>& instructions) const override;
};

// Cat care plan - final prevents further inheritance
class CatCarePlan final : public CarePlan {
public:
	// Provides the cat's version of the base function
    std::vector<CareTask> generateDailyTasks(
        const std::vector<CareInstruction>& instructions) const override;
};

// Stores an animal and its care information
class AnimalRecord {
public:
	// Creates an animal record with its information and care plan
    AnimalRecord(std::string id, std::string name, std::string species,
                 std::unique_ptr<CarePlan> carePlan,
                 std::vector<CareInstruction> careInstructions);

    // Getters for animal info/tasks - lets other code read data without changing it (const)
    const std::string& id() const;
    const std::string& name() const;
    const std::string& species() const;
    const std::vector<CareTask>& dailyTasks() const;

    // Uses the animal's care plan to create the checklist
    void generateDailyChecklist();
	// Overloads - complete a task by index (position) or by name
    void markTaskComplete(std::size_t taskIndex);
    void markTaskComplete(const std::string& taskName);

private:
    // Allows CareBoard to save and restore this animal's private data.
    friend class CareBoard;
    friend class CareBoardFileStore;

    std::string id_;
    std::string name_;
    std::string species_;
    // Owns dog/cat plan through a CarePlan pointer - unique_ptr automatically deletes the plan when the animal is deleted
    std::unique_ptr<CarePlan> carePlan_;
    // Composition - the animal contains instructions/tasks
    std::vector<CareInstruction> careInstructions_;
    std::vector<CareTask> dailyTasks_;
};

// Manages all registered animals
class CareBoard {
public:
    // Adds an animal to the board
    void registerAnimal(AnimalRecord animal);
    // Generates checklists for all animals
    void generateDailyChecklists();
	// Finds the animal by ID and completes the task by index or name
    void markTaskComplete(const std::string& animalId, std::size_t taskIndex);
    void markTaskComplete(const std::string& animalId,
                          const std::string& taskName);
    // Lets GUI read the animal list without changing
    const std::vector<AnimalRecord>& animals() const;
    // Saves records to a file
    void saveToFile(const std::filesystem::path& path) const;
    // Loads records from a file
    void loadFromFile(const std::filesystem::path& path);
    // Displays info in the console
    void printDailyChecklists() const;
    void printUnfinishedCare() const;

private:
    // Lets the file-storage class access private records
    friend class CareBoardFileStore;
	// Composition - the board contains animal records
    std::vector<AnimalRecord> animals_;
};

#endif
