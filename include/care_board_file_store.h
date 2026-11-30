// Prevents multiple inclusion of this header file
#ifndef CARE_BOARD_FILE_STORE_H
#define CARE_BOARD_FILE_STORE_H

#include <filesystem>

// Tells the compiler that the CareBoard class exists
class CareBoard;

// Handles saving and loading the board's data
class CareBoardFileStore {
public:
    // Saves the board without changing it
	static void save(const CareBoard& board,
   // static means no CareBoardFileStore object is needed to call this function
                     const std::filesystem::path& path);
    // Loads file data into the supplied board
    static void load(CareBoard& board,
                     const std::filesystem::path& path);
};

#endif
