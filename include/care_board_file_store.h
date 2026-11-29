#ifndef CARE_BOARD_FILE_STORE_H
#define CARE_BOARD_FILE_STORE_H

#include <filesystem>

class CareBoard;

class CareBoardFileStore {
public:
    static void save(const CareBoard& board,
                     const std::filesystem::path& path);
    static void load(CareBoard& board,
                     const std::filesystem::path& path);
};

#endif
