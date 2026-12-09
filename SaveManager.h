#ifndef SAVEMANAGER_H
#define SAVEMANAGER_H

#include <QString>
#include <array>

struct SaveSlotData {
    int  slotIndex        = 1;     // 1..3
    bool exists           = false;
    int  highestUnlocked  = 1;     // 1..5
    int  totalClues       = 0;
    std::array<bool, 5> levelCleared = {false, false, false, false, false};
    std::array<int, 5>  bestTimeSec  = {0, 0, 0, 0, 0}; // 0 = no record
};

class SaveManager
{
public:
    static SaveSlotData loadSlot(int slotIndex);
    static bool saveSlot(const SaveSlotData& data);
    static bool deleteSlot(int slotIndex);
    static void recordLevelClear(int slotIndex, int levelNumber, int elapsedSeconds, int cluesEarned);

private:
    static QString slotFilePath(int slotIndex);
};

#endif // SAVEMANAGER_H