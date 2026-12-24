#ifndef TARGET_GAME_UI_TARGETS_TSUPPORT_H
#define TARGET_GAME_UI_TARGETS_TSUPPORT_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/nghresfile.h"

class Interaction;

class UIStringGenerator
{
public:
    char* operator[](int i) const { return GetString(i); }
    int Size() const { return m_NumStrings; }
    UIStringGenerator(const char* baseString, int numStrings, int minFieldSize);
    char* GetString(int i) const;
    ~UIStringGenerator();

protected:
    char** m_Strings;
    int m_NumStrings;
};

class IHRecord
{
public:
    virtual ~IHRecord() {}
    void InsertAfter(IHRecord* record);
    void InsertBefore(IHRecord* record);

    IHRecord* prev;
    IHRecord* next;
    IHRecord* parent;
    IHRecord* nextChild;
    Interaction* action;
    BString2 name;
};

class SerializeUIGameData
{
public:
    static const int kNumLoadBuffers = 4;
    static const unsigned int kLoadBufferSize = 1024;

    enum eUIGameData_Direction
    {
        eUIGameData_Unknown0 = 0,
        eUIGameData_Unknown1 = 1,
        eUIGameData_Default = 2
    };

public:
    static void SetupDefaultUIData()
    {
        SerializeUIData(0, (const unsigned int*)m_pLoadBuffers, eUIGameData_Default, true);
        SerializeUIData(1, (const unsigned int*)m_pLoadBuffers, eUIGameData_Default, true);
    }
    static void Load(NghResFile::SectionID section, const NghResFile::SaveRecord& saveRec);
    static void AllocateLoadBuffers();
    static int GetCharacterFromSection(NghResFile::SectionID section);
    static void SaveComplete(NghResFile::SectionID, const NghResFile::SaveRecord&);
    static void SerializeUIData(int, const unsigned int*, SerializeUIGameData::eUIGameData_Direction, bool);
    static void Save(NghResFile::SectionID, NghResFile::SaveRecord&) {}

    static unsigned int* m_pLoadBuffers[kNumLoadBuffers];
    static unsigned int* m_pBuffer;
    static bool m_bInitialized;
};

void FillNumberField(char* buffer, int i, int minFieldSize);

#endif
