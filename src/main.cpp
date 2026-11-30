#include "care_board.h"

// Qt tools
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>
#include <QFileDialog>

#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char* argv[]) {
    // Starts Qt and creates the apps data
    QApplication app(argc, argv);
    CareBoard board;

    // Creates the main window
    QMainWindow window;
    window.setWindowTitle("Animal Shelter Care Board");
    window.resize(900, 650);

    // Holds the pages and shows one at a time
    auto* pages = new QStackedWidget(&window);
    window.setCentralWidget(pages);
    // Helper that creates a page with a heading and vertical layout - [pages] lets this lambda use the pages pointer
    const auto makePage = [pages](const QString& title) {
        auto* page = new QWidget();
        auto* layout = new QVBoxLayout(page);
        auto* helpText = new QLabel(title);
        helpText->setWordWrap(true);
        layout->addWidget(helpText);
        pages->addWidget(page);
        // First = page, second = layout
        return std::pair<QWidget*, QVBoxLayout*>(page, layout);
    };

    // Creates the home page
    auto* homePage = new QWidget();
    auto* homeLayout = new QVBoxLayout(homePage);
    auto* homeTitle = new QLabel("Animal Shelter Care Board");
    homeTitle->setObjectName("pageHeading");
    auto* homeDescription =
        new QLabel("Choose an option to manage routine animal care.");
    homeLayout->addWidget(homeTitle);
    homeLayout->addWidget(homeDescription);
    
    // Creates the animal entry form
    auto addAnimalPage =
        makePage("Enter the animal's information below.");
    auto* idInput = new QLineEdit();
    auto* nameInput = new QLineEdit();
    auto* speciesInput = new QComboBox();

    // A dropdown menu showing options for dog or cat
    speciesInput->addItems({"Dog", "Cat"});
    auto* animalForm = new QFormLayout();
    animalForm->addRow("Animal ID:", idInput);
    animalForm->addRow("Name:", nameInput);
    animalForm->addRow("Species:", speciesInput);
    addAnimalPage.second->addLayout(animalForm);
    auto* saveAnimalButton = new QPushButton("Add animal");
    addAnimalPage.second->addWidget(saveAnimalButton);

    // These controls are created to be used in multiple pages, added to pages later
    auto* generateButton = new QPushButton("Generate checklists");
    auto* generateStatus = new QLabel();
    
    // Creates the page showing all tasks using a table
    auto checklistPage = makePage("Daily checklists");
    auto* checklistTable = new QTableWidget();
    checklistPage.second->addWidget(checklistTable);

    // Creates the page for marking a task as complete
    auto completePage = makePage("Select an unfinished checklist task, then mark it complete.");
    auto* completeTable = new QTableWidget();
    auto* completeButton = new QPushButton("Mark selected task complete");
    completePage.second->addWidget(completeTable);
    completePage.second->addWidget(completeButton);

    // Creates the page showing unfinished care
    auto unfinishedPage = makePage( "Review all care tasks that are not yet complete.");
    auto* unfinishedTable = new QTableWidget();
    unfinishedPage.second->addWidget(unfinishedTable);

    pages->addWidget(homePage);

    // Gives all task tables the same columns and settings (table formatting)
    const auto configureTaskTable = [](QTableWidget* table) {
        table->setColumnCount(6);
        table->setHorizontalHeaderLabels(
            {"Animal ID", "Animal", "Species", "Task", "Details", "Status"});
        // Makes the columns fill the table width
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        // Allows one whole row to be selected
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        // Users can't edit table cells directly
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setVisible(false);
    };
    configureTaskTable(checklistTable);
    configureTaskTable(completeTable);
    configureTaskTable(unfinishedTable);

    // Fills a table using the board's current data
    const auto populateTaskTable = [&board](QTableWidget* table, // [&board] uses the original board rather than a copy
                                            bool unfinishedOnly, // hide completed tasks
                                            bool selectableTasks) { // allow unfinished tasks to be selected
        // Removes old merged cells and rows before refreshing
        table->clearSpans();
        table->setRowCount(0);

        for (const AnimalRecord& animal : board.animals()) {
            for (std::size_t index = 0; index < animal.dailyTasks().size();++index) {
                const CareTask& task = animal.dailyTasks()[index];
                // Skips finished tasks when showing unfinished tasks
                if (unfinishedOnly && task.completed) {
                    continue;
                }

                const int row = table->rowCount();
                table->insertRow(row);
                // Converts application data into Qt text
                const QStringList values = {
                    QString::fromStdString(animal.id()),
                    QString::fromStdString(animal.name()),
                    QString::fromStdString(animal.species()),
                    QString::fromStdString(task.category + " - " + task.taskName),
                    QString::fromStdString(task.details),
                    task.completed ? QString::fromUtf8("\xe2\x9c\x93 Done")
                                   : QStringLiteral("Pending")};

                // Adds each value to its table cell
                for (int column = 0; column < values.size(); ++column) {
                    auto* item = new QTableWidgetItem(values[column]);
                    // Only unfinished tasks can be selected for completion
                    if (selectableTasks && !task.completed) {
                        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
                    } else {
                        item->setFlags(Qt::ItemIsEnabled);
                    }
                    table->setItem(row, column, item);
                }

                // Stores hidden info for the completion button
                if (selectableTasks && !task.completed) {
                    auto* animalIdItem = table->item(row, 0);
                    // Animal ID
                    animalIdItem->setData(
                        Qt::UserRole, QString::fromStdString(animal.id()));
                    // Task index
                    animalIdItem->setData(
                        Qt::UserRole + 1,
                        QVariant::fromValue<qulonglong>(index));
                    // Task name used by the completion overload
                    animalIdItem->setData(
                        Qt::UserRole + 2,
                        QString::fromStdString(task.taskName));
                }
            }
        }

        // Shows a message when no tasks match this view
        if (table->rowCount() == 0) {
            const int row = table->rowCount();
            table->insertRow(row);
            auto* emptyItem = new QTableWidgetItem(
                "No tasks to display. Generate daily checklists first.");
            emptyItem->setFlags(Qt::ItemIsEnabled);
            table->setItem(row, 0, emptyItem);
            // Makes the message stretch across all columns
            table->setSpan(row, 0, 1, table->columnCount());
        }
    };

    // Adds a styled "Back to menu" button to a page
    const auto addBackButton = [&pages, homePage](QVBoxLayout* layout) {
        auto* backButton = new QPushButton("Back to menu");
        layout->addWidget(backButton);
        backButton->setMinimumHeight(48);
        backButton->setMaximumWidth(300);
        // Sets the button's normal and hover appearance
        backButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #080808;"
            "    border: 0.5px solid #ccc;"
            "    border-radius: 8px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #BAAFAF;"
            "}"
        );
        layout->setAlignment(Qt::AlignCenter);
        // Runs this lambda when the button is clicked
        QObject::connect(backButton, &QPushButton::clicked, pages,
                         [pages, homePage]() { pages->setCurrentWidget(homePage); });
    };

    addBackButton(addAnimalPage.second);
    addBackButton(checklistPage.second);
    addBackButton(completePage.second);
    addBackButton(unfinishedPage.second);

    // Helper for switching to a requested page
    const auto navigateTo = [pages](QWidget* page) {
        pages->setCurrentWidget(page);
    };

    // Creates a styled home-menu button and returns it
    const auto addMenuButton = [homeLayout](const QString& title) {
        auto* button = new QPushButton(title);
        button->setMinimumHeight(48);
        button->setMaximumWidth(300);
        button->setStyleSheet(
            "QPushButton {"
            "    background-color: #080808;"
            "    border: 0.5px solid #ccc;"
            "    border-radius: 8px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #BAAFAF;"
            "}"
        );
        homeLayout->addWidget(button);
        homeLayout->addSpacing(12);
        homeLayout->setAlignment(Qt::AlignCenter);
        return button;
    };

    // Creates the home-menu buttons
    auto* addMenuButtonWidget = addMenuButton("Add an animal");
    auto* generateMenuButton = addMenuButton("Generate daily checklists");
    auto* checklistMenuButton = addMenuButton("View daily checklists");
    auto* completeMenuButton = addMenuButton("Mark a task complete");
    auto* unfinishedMenuButton = addMenuButton("View unfinished care");
    auto* saveBoardButton = addMenuButton("Save records");
    auto* loadBoardButton = addMenuButton("Load records");
    auto* exitButton = addMenuButton("Exit");
	// Displays short updates on the home page (ex: "Daily checklists generated.")
    auto* homeStatus = new QLabel();
    homeLayout->addWidget(homeStatus);
    homeLayout->addStretch();

    // [ADD ANIMAL] Opens the animal entry page
    QObject::connect(addMenuButtonWidget, &QPushButton::clicked, &window,
                     [navigateTo, addAnimalPage]() {
                         navigateTo(addAnimalPage.first);
                     });
    // [GENERATE CHECKLISTS]Generates the checklists and refreshes all task tables - [&] lets lambda use needed variables by reference
    QObject::connect(generateMenuButton, &QPushButton::clicked, &window, [&]() {
        board.generateDailyChecklists();

        populateTaskTable(checklistTable, false, false);
        populateTaskTable(completeTable, false, true);
        populateTaskTable(unfinishedTable, true, false);

        QMessageBox::information(
            &window, "Checklists", "Daily checklists generated.");
        });

    // [VIEW CHECKLISTS] Refreshes and opens the daily checklist page
    QObject::connect(checklistMenuButton, &QPushButton::clicked, &window,
                     [navigateTo, checklistPage, &populateTaskTable,
                      checklistTable]() {
                         populateTaskTable(checklistTable, false, false);
                         navigateTo(checklistPage.first);
                     });

    // [MARK TASK COMPLETE] Refreshes and opens the task completion page
    QObject::connect(completeMenuButton, &QPushButton::clicked, &window,
                     [navigateTo, completePage, &populateTaskTable,
                      completeTable]() {
                         populateTaskTable(completeTable, false, true);
                         navigateTo(completePage.first);
                     });
	// [VIEW UNFINISHED CARE] Refreshes and opens the unfinished care page
    QObject::connect(unfinishedMenuButton, &QPushButton::clicked, &window,
                     [navigateTo, unfinishedPage, &populateTaskTable,
                      unfinishedTable]() {
                         populateTaskTable(unfinishedTable, true, false);
                         navigateTo(unfinishedPage.first);
                     });
    // [EXIT] Closes the app
    QObject::connect(exitButton, &QPushButton::clicked, &window,
                     &QMainWindow::close);
    // Convert the filename to the correct Windows or Mac path type.
    const auto nativePath = [](const QString& filename) {
#ifdef _WIN32
        return std::filesystem::path(filename.toStdWString());
#else
        return std::filesystem::path(filename.toStdString());
#endif
        };

    // Save the current board.
    QObject::connect(saveBoardButton, &QPushButton::clicked, &window, [&]() {
        const QString filename = QFileDialog::getSaveFileName(
            &window,
            "Save care records",
            "shelter_records.txt",
            "Care records (*.txt);;All files (*)");

        // Cancelling the diaglog leaves the board unchanged
        if (filename.isEmpty()) {
            return; // User canceled.
        }

        try {
            board.saveToFile(nativePath(filename));

            homeStatus->setText("Records saved.");
            QMessageBox::information(
                &window, "Saved", "Care records saved.");
        }
        catch (const std::exception& error) {
            // Shows the error reported by the saving code
            QMessageBox::warning(
                &window, "Could not save records",
                QString::fromUtf8(error.what()));
        }
        });

    // Load a saved board.
    QObject::connect(loadBoardButton, &QPushButton::clicked, &window, [&]() {
        const QString filename = QFileDialog::getOpenFileName(
            &window,
            "Load care records",
            QString(),
            "Care records (*.txt);;All files (*)");

        if (filename.isEmpty()) {
            return;
        }

        // Asks before replacing a board that contains animals
        if (!board.animals().empty()) {
            const auto answer = QMessageBox::question(
                &window,
                "Replace records?",
                "Loading replaces current records. Save first if needed. Continue?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);

            if (answer != QMessageBox::Yes) {
                return;
            }
        }

        try {
            board.loadFromFile(nativePath(filename));

            // Displays the newly loaded data
            populateTaskTable(checklistTable, false, false);
            populateTaskTable(completeTable, false, true);
            populateTaskTable(unfinishedTable, true, false);

            homeStatus->setText("Records loaded.");
            QMessageBox::information(
                &window, "Loaded", "Care records loaded.");
        }
        catch (const std::exception& error) {
            // Displays the loading error to the user
            QMessageBox::warning(
                &window, "Could not load records",
                QString::fromUtf8(error.what()));
        }
        });

	// Reads the form when Add animal is clicked, creates the animal, and returns to the home page
    QObject::connect(saveAnimalButton, &QPushButton::clicked, &window, [&]() {
        // Removes spaces from the beginning and end
        const QString id = idInput->text().trimmed();
        const QString name = nameInput->text().trimmed();
		// Gives quick feedback if required fields are empty
        if (id.isEmpty() || name.isEmpty()) {
            QMessageBox::warning(&window, "Missing information",
                                 "Enter both an animal ID and name.");
            return;
        }

        const bool isDog = speciesInput->currentText() == "Dog";
        std::unique_ptr<CarePlan> plan;
        std::vector<CareInstruction> instructions;
        // Chooses the care plan and starter instructions
        if (isDog) {
            plan = std::make_unique<DogCarePlan>();
            instructions = {{"Feeding", "Follow staff instructions."},
                            {"Walk", "Follow staff instructions."}};
        } else {
            plan = std::make_unique<CatCarePlan>();
            instructions = {{"Feeding", "Follow staff instructions."},
                            {"Litter check", "Follow staff instructions."}};
        }

        try {
            // Converts Qt text and transfers the plan to the animal - CareBoard checks rules like dupe IDs
            board.registerAnimal(AnimalRecord(
                id.toStdString(), name.toStdString(),
                isDog ? "dog" : "cat", std::move(plan),
                std::move(instructions)));
            // Clears the form after a successful add
            idInput->clear();
            nameInput->clear();
            homeStatus->setText(QString("%1 was added.")
                                    .arg(QString::fromStdString(name.toStdString())));
            navigateTo(homePage);
        } catch (const std::exception& error) {
            QMessageBox::warning(&window, "Could not add animal",
                                 QString::fromUtf8(error.what()));
        }
    });
    // Handler for the extra generation button created above - not currently shown on layout
    QObject::connect(generateButton, &QPushButton::clicked, &window, [&]() {
        board.generateDailyChecklists();
        populateTaskTable(checklistTable, false, false);
        populateTaskTable(completeTable, false, true);
        populateTaskTable(unfinishedTable, true, false);
        generateStatus->setText("Daily checklists generated.");
    });
    // Completes the task selected in the table
    QObject::connect(completeButton, &QPushButton::clicked, &window, [&]() {
        const int selectedRow = completeTable->currentRow();
        // Gets the first cell, or nullptr if no row is currently selected
        auto* selectedItem =
            selectedRow >= 0 ? completeTable->item(selectedRow, 0) : nullptr;
        // Rejects rows without the hidden task info
        if (selectedItem == nullptr ||
            !selectedItem->data(Qt::UserRole).isValid() ||
            !selectedItem->data(Qt::UserRole + 1).isValid() ||
            !selectedItem->data(Qt::UserRole + 2).isValid()) {
            QMessageBox::information(
                &window, "Select a task",
                "Select an unfinished checklist task first.");
            return;
        }

        // Reads the animal ID and task name stored in a row
        const std::string animalId =
            selectedItem->data(Qt::UserRole).toString().toStdString();
        const std::string taskName =
            selectedItem->data(Qt::UserRole + 2).toString().toStdString();
        try {
            // Uses the overload that accepts a task name
            board.markTaskComplete(animalId, taskName);
            // Updates every view after the change
            populateTaskTable(completeTable, false, true);
            populateTaskTable(checklistTable, false, false);
            populateTaskTable(unfinishedTable, true, false);
        } catch (const std::exception& error) {
            QMessageBox::warning(&window, "Could not update task",
                                 QString::fromUtf8(error.what()));
        }
    });

    // Starts on the home page and displays the window
    pages->setCurrentWidget(homePage);
    window.show();
    // Keeps the app running while listening for clicks and other events
    return app.exec();
}
