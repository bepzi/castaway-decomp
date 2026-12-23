#ifndef TARGET_GAME_UI_CORE_UI2D_H
#define TARGET_GAME_UI_CORE_UI2D_H

#include "common/base/e_standard_macros.h"

class ERShader;

class UI2DEntry
{
public:
    const char* flashName;
    unsigned int shaderId;
    int colorIndex;
    const char* className;
    ERShader* shader;
    bool asyncLoadPending;
    bool asyncStateChangePending;
    unsigned int extraAddRefedID;
    bool stateRequestSuccess;
};

class UI2D
{
public:
    static const int kNumRecords = 400;

public:
    class UI2DRecord;
    class UI2DRecord
    {
    public:
        virtual ~UI2DRecord() {}
        UI2DRecord()
        {
            prev = NULL;
            next = NULL;
            entry.flashName = NULL;
            entry.shaderId = 0;
            entry.colorIndex = 0;
            entry.className = NULL;
            entry.shader = NULL;
            entry.asyncLoadPending = false;
            entry.asyncStateChangePending = false;
            entry.extraAddRefedID = 0;
            entry.stateRequestSuccess = false;
        }

        UI2D::UI2DRecord* prev;
        UI2D::UI2DRecord* next;
        UI2DEntry entry;
    };

    virtual ~UI2D();
    UI2D();
    void AddEntry(const char* flashName,
                  unsigned int shaderId,
                  ERShader* pShader,
                  const char* className,
                  int colorIndex);
    void RemoveEntry(UI2D::UI2DRecord* record);
    bool InstallEntry(const char* flashName, unsigned int shaderId, const char* className, int colorIndex);
    bool InstallEntry(const char* flashName, ERShader* pShader, const char* className, int colorIndex);
    UI2D::UI2DRecord* FindEntry(const char* flashName);
    bool UnInstallEntry(const char* flashName);
    bool UnInstallAllEntries(const char* className);
    bool ContainsEntry(const char* flashName);
    ERShader* GetShader(const char* flashName);
    static UI2D* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UI2D;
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

    static UI2D* s_pInstance;

private:
    UI2D::UI2DRecord* m_head;
    UI2D::UI2DRecord* m_tail;
    UI2D::UI2DRecord* m_freelist;
    ERShader* m_placeHolderShader;
};

#endif
