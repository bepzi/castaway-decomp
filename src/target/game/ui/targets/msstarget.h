#ifndef TARGET_GAME_UI_TARGETS_MSSTARGET_H
#define TARGET_GAME_UI_TARGETS_MSSTARGET_H

#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/optionsrecon.h"

class ERC;

extern unsigned int gMSSMusicIDs[OptionsRecon::kNumMusicGenres][OptionsRecon::kMaxSongsPerGenre];

class MSSTarget : public UIObjectBase
{
public:
    static const int kMaxLocNameLength = 16;
    static const size_t kNumSongFlags = 32;
    static const size_t kReturnStringSize = 1024;

public:
    virtual ~MSSTarget();
    virtual void SetVariable(const char* varname, const char* varvalue);
    virtual char* GetVariable(const char* varname);
    virtual unsigned short* GetLocalizable(const char* ref);
    virtual void Update();
    virtual void Draw(ERC*);
    MSSTarget();
    bool MusicSelectionsModified() const;
    bool ResetSelection();
    bool RememberMusicSelections();
    bool CommitMusicSelections();
    bool get_MSS_entries(char* pResult);
    size_t getSongCount(int genre) const;
    bool setIsMusicEnabled(int genre, int song, bool enabled);
    bool getIsMusicEnabled(int genre, int song) const;

    UIDialog m_UIDialog;
    unsigned int m_ControllerFilterID;
    int m_SelectedGenre;
    int m_SelectedSong;
    unsigned int m_EditBuffer[OptionsRecon::kNumMusicGenres];
    char m_GetLocGenres[OptionsRecon::kNumMusicGenres][kMaxLocNameLength];
    char m_GetLocSongs[OptionsRecon::kNumMusicGenres][OptionsRecon::kMaxSongsPerGenre][kMaxLocNameLength];
    char m_GetLocArtists[OptionsRecon::kNumMusicGenres][OptionsRecon::kMaxSongsPerGenre][kMaxLocNameLength];
};

#endif
