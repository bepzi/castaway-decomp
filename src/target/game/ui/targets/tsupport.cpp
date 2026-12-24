#include "target/game/ui/targets/tsupport.h"
#include "common/base/e_standard_heap.h"

unsigned int* SerializeUIGameData::m_pBuffer = NULL;
bool SerializeUIGameData::m_bInitialized = false;
unsigned int* SerializeUIGameData::m_pLoadBuffers[kNumLoadBuffers] = { NULL };

void SerializeUIGameData::Load(NghResFile::SectionID section, const NghResFile::SaveRecord& saveRec)
{
    bool bValid = true;
    int character = 0;
    if (section == NghResFile::UIxxSection1ID)
    {
        character = 0;
    }
    else if (section == NghResFile::UIxxSection2ID)
    {
        character = 1;
    }
    else if (section == NghResFile::UIxxSection3ID)
    {
        character = 2;
    }
    else if (section == NghResFile::UIxxSection4ID)
    {
        character = 3;
    }
    else
    {
        bValid = false;
    }

    if (bValid)
    {
        memcpy(m_pLoadBuffers[character], saveRec.ptr, saveRec.size < kLoadBufferSize ? saveRec.size : kLoadBufferSize);
    }
}

void SerializeUIGameData::AllocateLoadBuffers()
{
    for (int i = 0; i < kNumLoadBuffers; i++)
    {
        if (m_pLoadBuffers[i])
        {
            MainHeap()->Free(m_pLoadBuffers[i]);
            m_pLoadBuffers[i] = NULL;
        }

        if (!m_pLoadBuffers[i])
        {
            m_pLoadBuffers[i] = (unsigned int*)MainHeap()->MallocWrapper(kLoadBufferSize, 0);
        }
    }
}

void SerializeUIGameData::SaveComplete(NghResFile::SectionID, const NghResFile::SaveRecord&)
{
    if (m_pBuffer)
    {
        MainHeap()->Free(m_pBuffer);
        m_pBuffer = NULL;
    }
}

void SerializeUIGameData::SerializeUIData(int, const unsigned int*, SerializeUIGameData::eUIGameData_Direction, bool) {}

int SerializeUIGameData::GetCharacterFromSection(NghResFile::SectionID section)
{
    int character = 0;
    if (section == NghResFile::UIxxSection2ID)
    {
        character = 1;
    }
    else if (section == NghResFile::UIxxSection3ID)
    {
        character = 2;
    }
    else if (section == NghResFile::UIxxSection4ID)
    {
        character = 3;
    }
    return character;
}

void IHRecord::InsertAfter(IHRecord* record)
{
    prev = record;
    next = record->next;
    record->next = this;
    if (next)
    {
        next->prev = this;
    }
}

void IHRecord::InsertBefore(IHRecord* record)
{
    next = record;
    prev = record->prev;
    record->prev = this;
    if (prev)
    {
        prev->next = this;
    }
}

void FillNumberField(char* buffer, int i, int minFieldSize)
{
    char formatBuffer[10];
    strcpy(formatBuffer, "%0");
    Sprintf(formatBuffer + 2, "%d", minFieldSize);
    strcat(formatBuffer, "d");
    Sprintf(buffer, formatBuffer, i);
}

UIStringGenerator::UIStringGenerator(const char* baseString, int numStrings, int minFieldSize)
{
    m_NumStrings = numStrings;
    m_Strings = new char*[numStrings];
    int stringSize = strlen(baseString) + minFieldSize + 1;
    char scratchSpace[20];
    for (int i = 0; i < m_NumStrings; i++)
    {
        m_Strings[i] = new char[stringSize];
        FillNumberField(scratchSpace, i, minFieldSize);
        Sprintf(m_Strings[i], baseString, scratchSpace);
    }
}

char* UIStringGenerator::GetString(int i) const
{
    if (i >= 0 && i < m_NumStrings)
    {
        return m_Strings[i];
    }
    return NULL;
}

UIStringGenerator::~UIStringGenerator()
{
    for (int i = 0; i < m_NumStrings; i++)
    {
        delete[] m_Strings[i];
    }
    delete[] m_Strings;
}
