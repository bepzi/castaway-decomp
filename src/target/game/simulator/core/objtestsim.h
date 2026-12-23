#ifndef TARGET_GAME_SIMULATOR_CORE_OBJTESTSIM_H
#define TARGET_GAME_SIMULATOR_CORE_OBJTESTSIM_H

class Interaction;
class InteractionList;
class StackElem;
class TTabScratchEntry;
class cXObject;
class cXPerson;

class InteractionList
{
public:
    class iterator;
    class iterator
    {
    public:
        Interaction* operator++();
        iterator(Interaction* p0) { m_pInteraction = p0; }
        iterator(const InteractionList::iterator& p0) { m_pInteraction = p0.m_pInteraction; }

        iterator() { m_pInteraction = NULL; }

        Interaction* operator->() const { return m_pInteraction; }

        operator Interaction*() const { return m_pInteraction; }

    private:
        friend class InteractionList;

        Interaction* m_pInteraction;
    };

    InteractionList();
    ~InteractionList();
    size_t size() const;
    void push_back(const Interaction& x);
    void push_back(Interaction* node);
    void push_back(cXPerson* person, cXObject* obj, int treeTabEntryIndex, int priority);
    void push_back(cXPerson* person, cXPerson* otherPerson);
    void remove(const InteractionList::iterator& removeEntry);
    void clear();
    static void increment(InteractionList::iterator& it);
    InteractionList::iterator begin() const { return iterator(m_pFirst); }

    InteractionList::iterator end() const { return iterator((Interaction*)NULL); }

private:
    Interaction* m_pFirst;
    Interaction* m_pLast;
};

class ObjTestSim
{
public:
    ObjTestSim(cXPerson* person);
    ObjTestSim(cXPerson* person, cXObject* obj);
    ~ObjTestSim();
    void SetStackObject(cXObject* obj);
    void TestInteraction(Interaction* interaction,
                         bool autonomous,
                         bool bRunPrefixTree,
                         bool bRunCheckTree,
                         TTabScratchEntry** modifiedEntry);
    static void SetupInteractionColors(Interaction* pInteraction, short checkTreeResult);
    void AppendInteractionsForMenu(InteractionList& interactions, int numToAdd, bool bSameTileOnlyInDC);
    int RunMenuCheckTree(InteractionList& interactions, Interaction& interaction);
    static bool IsMenuInProgress();
    static void MakeNewMenuItem(const unsigned short* name,
                                const short* stackVars,
                                StackElem* elem,
                                short interactionResult);
    void AppendInteractionsForAuto(InteractionList& intVector);
    static TTabScratchEntry* GetCheckTreeAds() { return sCheckTreeModEntry; }

    static ObjTestSim* sMenuBuilder;
    static InteractionList* sMenu;
    static Interaction* sInteraction;
    static TTabScratchEntry* sCheckTreeModEntry;

private:
    cXPerson* fPerson;
    cXObject* fStackObject;
    signed short fTempStash[cXObject::kNumTemps];
    cXPerson* fStashed;
};

#endif
