#ifndef TARGET_GAME_UI_CORE_UI3D_H
#define TARGET_GAME_UI_CORE_UI3D_H

#include "target/game/ui/core/callback.hpp"
#include "common/base/e_standard_macros.h"

class CUnlockDisplay;

class UI3DEntry
{
public:
    const char* flashName;
    unsigned int characterID;
    unsigned int modelID;
    unsigned int animationID;
    const char* className;
    CUnlockDisplay* pDisplay;
    int colorIndex;
};

class UI3D
{
public:
    static const int kNumRecords = 16;

public:
    class UI3DRecord;
    class UI3DRecord
    {
    public:
        virtual ~UI3DRecord() {}
        UI3DRecord()
        {
            prev = NULL;
            next = NULL;
            entry.flashName = NULL;
            entry.characterID = 0;
            entry.modelID = 0;
            entry.animationID = 0;
            entry.className = NULL;
            entry.pDisplay = NULL;
            entry.colorIndex = 0;
        }

        UI3D::UI3DRecord* prev;
        UI3D::UI3DRecord* next;
        UI3DEntry entry;
    };

    virtual ~UI3D();
    UI3D();
    void AddEntry(const char* flashName,
                  unsigned int characterID,
                  unsigned int modelID,
                  unsigned int animationID,
                  int colorIndex,
                  const char* className);
    void RemoveEntry(UI3D::UI3DRecord* record);
    bool InstallEntry(const char* flashName,
                      unsigned int characterID,
                      unsigned int modelID,
                      unsigned int animationID,
                      const char* className,
                      int colorIndex);
    UI3D::UI3DRecord* FindEntry(const char* flashName);
    bool UnInstallEntry(const char* flashName);
    bool UnInstallAllEntries(const char* className);
    bool ContainsEntry(const char* flashName);
    void Update3D();
    CUnlockDisplay* GetDisplayObject(const char* flashName);
    static UI3D* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UI3D;
        }
        return s_pInstance;
    }
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static UI3D* s_pInstance;

private:
    UI3D::UI3DRecord* m_head;
    UI3D::UI3DRecord* m_tail;
    UI3D::UI3DRecord* m_freelist;
    CBFunctor0 m_updateFtor;
};

#endif
