#include "target/game/ui/targets/msstarget.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/base/core/wcharutil.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/core/e_audio.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/audiostreams.h"

static const char* const MSSTargetName = "MSSTarget";
static const char* const MSS_exists = "MSS_exists";
static const char* const MSS_entries = "MSS_entries";
static const char* const MSS_hilite = "MSS_hilite";
static const char* const MSS_enable = "MSS_enable";
static const char* const MSS_play = "MSS_play";
static const char* const MSS_stop = "MSS_stop";
unsigned int gMSSMusicIDs[OptionsRecon::kNumMusicGenres][OptionsRecon::kMaxSongsPerGenre] = {
    { 0 },
    { kAudioStream_music_stereo_pop01, kAudioStream_music_stereo_pop02, kAudioStream_music_stereo_pop03,
      kAudioStream_music_stereo_pop04, kAudioStream_music_stereo_pop05 },
    { kAudioStream_music_stereo_reggae01, kAudioStream_music_stereo_reggae02, kAudioStream_music_stereo_reggae03,
      kAudioStream_music_stereo_reggae04, kAudioStream_music_stereo_reggae05, kAudioStream_music_stereo_reggae06 },
    { kAudioStream_music_stereo_surf01, kAudioStream_music_stereo_surf02, kAudioStream_music_stereo_surf03,
      kAudioStream_music_stereo_surf04, kAudioStream_music_stereo_surf05 },
    { kAudioStream_music_stereo_world01, kAudioStream_music_stereo_world02, kAudioStream_music_stereo_world03,
      kAudioStream_music_stereo_world04, kAudioStream_music_stereo_world05, kAudioStream_music_stereo_world06 },
    { kAudioStream_music_stereo_bigband01, kAudioStream_music_stereo_bigband02, kAudioStream_music_stereo_bigband03,
      kAudioStream_music_stereo_bigband04 },
};

MSSTarget::MSSTarget()
{
    size_t index;
    m_ControllerFilterID = 0;
    m_SelectedGenre = 1;
    m_SelectedSong = 0;
    memset(m_EditBuffer, 0, sizeof(m_EditBuffer));
    memset(m_GetLocGenres, 0, sizeof(m_GetLocGenres));
    memset(m_GetLocSongs, 0, sizeof(m_GetLocSongs));
    RememberMusicSelections();

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &MSSTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &MSSTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &MSSTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &MSSTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &MSSTarget::Draw);
    m_className = MSSTargetName;
    UIObjectBaseInit();

    InstallGetVariableCommand(MSS_exists);
    InstallGetVariableCommand(MSS_entries);

    InstallSetVariableCommand(MSS_hilite);
    InstallSetVariableCommand(MSS_enable);
    InstallSetVariableCommand(MSS_play);
    InstallSetVariableCommand(MSS_stop);

    InstallAudio("MSS_SndBrowse", kSample_ui_browse);
    InstallAudio("MSS_SndHit", kSample_ui_select);

    for (index = 1; index < OptionsRecon::kNumMusicGenres; index++)
    {
        Sprintf(m_GetLocGenres[index], "mss_genre_%d", index);
        InstallGetLocalizableCommand(m_GetLocGenres[index]);

        size_t songcount = getSongCount(index);
        for (size_t songindex = 0; songindex < songcount; songindex++)
        {
            Sprintf(m_GetLocSongs[index][songindex], "mss_song_%d_%d", index, songindex + 1);
            InstallGetLocalizableCommand(m_GetLocSongs[index][songindex]);
            Sprintf(m_GetLocArtists[index][songindex], "mss_artist_%d_%d", index, songindex + 1);
            InstallGetLocalizableCommand(m_GetLocArtists[index][songindex]);
        }
    }
}

MSSTarget::~MSSTarget() { UIObjectBaseClean(); }

void MSSTarget::SetVariable(const char* varname, const char* varvalue)
{
    if (UIObjectBase::varcmp(MSS_hilite, varname))
    {
        Sscanf(varvalue, "%d_%d", &m_SelectedGenre, &m_SelectedSong);
        m_SelectedSong--;
    }
    else if (UIObjectBase::varcmp(MSS_enable, varname))
    {
        bool bEnabled = AtoI(varvalue) != 0;
        setIsMusicEnabled(m_SelectedGenre, m_SelectedSong, bEnabled);
    }
    else if (UIObjectBase::varcmp(MSS_play, varname))
    {
        if (m_SelectedGenre >= 0 && m_SelectedGenre < OptionsRecon::kNumMusicGenres)
        {
            size_t songcount = getSongCount(m_SelectedGenre);
            if (m_SelectedSong < songcount)
            {
                _pActualAudio->PlayMusic(EPMDesc(gMSSMusicIDs[m_SelectedGenre][m_SelectedSong], true));
            }
        }
    }
    else if (UIObjectBase::varcmp(MSS_stop, varname))
    {
        _pActualAudio->StopMusic();
    }
}

char* MSSTarget::GetVariable(const char* varname)
{
    char* pResult = (char*)SimsAptMalloc(1024);
    if (!pResult)
        return NULL;

    pResult[0] = 0;
    if (UIObjectBase::varcmp(MSS_entries, varname))
    {
        get_MSS_entries(pResult);
    }
    else if (UIObjectBase::varcmp(MSS_exists, varname))
    {
        strcpy(pResult, "loaded");
    }

    strlen(pResult);
    return pResult;
}

unsigned short* MSSTarget::GetLocalizable(const char* ref)
{
    unsigned short widestring[4096] = { 0 };
    const unsigned short* const pString = _globals.GetPDAString(ref);
    if (pString)
        ewcscpy(widestring, pString);

    ewcslen(widestring);
    UIObjectBase::doUIQDStringSubstitution(widestring);
    ewcslen(widestring);

    unsigned short* pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void MSSTarget::Update() {}

void MSSTarget::Draw(ERC*) {}

bool MSSTarget::MusicSelectionsModified() const
{
    if (!_globals.m_pOptionsRecon)
        return false;

    for (size_t index = 0; index < OptionsRecon::kNumMusicGenres; index++)
    {
        if (_globals.m_pOptionsRecon->m_MusicEnabled[index] != m_EditBuffer[index])
            return true;
    }

    return false;
}

bool MSSTarget::ResetSelection()
{
    m_SelectedGenre = 1;
    m_SelectedSong = 0;
    return true;
}

bool MSSTarget::RememberMusicSelections()
{
    if (!_globals.m_pOptionsRecon)
        return false;

    m_EditBuffer[0] = _globals.m_pOptionsRecon->m_MusicEnabled[0];
    m_EditBuffer[1] = _globals.m_pOptionsRecon->m_MusicEnabled[1];
    m_EditBuffer[2] = _globals.m_pOptionsRecon->m_MusicEnabled[2];
    m_EditBuffer[3] = _globals.m_pOptionsRecon->m_MusicEnabled[3];
    m_EditBuffer[4] = _globals.m_pOptionsRecon->m_MusicEnabled[4];
    m_EditBuffer[5] = _globals.m_pOptionsRecon->m_MusicEnabled[5];

    return true;
}

bool MSSTarget::CommitMusicSelections()
{
    if (!_globals.m_pOptionsRecon)
        return false;

    _globals.m_pOptionsRecon->m_MusicEnabled[0] = m_EditBuffer[0];
    _globals.m_pOptionsRecon->m_MusicEnabled[1] = m_EditBuffer[1];
    _globals.m_pOptionsRecon->m_MusicEnabled[2] = m_EditBuffer[2];
    _globals.m_pOptionsRecon->m_MusicEnabled[3] = m_EditBuffer[3];
    _globals.m_pOptionsRecon->m_MusicEnabled[4] = m_EditBuffer[4];
    _globals.m_pOptionsRecon->m_MusicEnabled[5] = m_EditBuffer[5];

    return true;
}

bool MSSTarget::get_MSS_entries(char* pResult)
{
    if (!pResult)
        return false;

    pResult[0] = 0;
    for (int genreindex = 1; genreindex < OptionsRecon::kNumMusicGenres; genreindex++)
    {
        if (pResult[0])
            strcat(pResult, ",");

        int songcount = getSongCount(genreindex);
        for (int songindex = 0; songindex < songcount; songindex++)
        {
            strcat(pResult, getIsMusicEnabled(genreindex, songindex) ? "1" : "0");
        }
    }

    return true;
}

size_t MSSTarget::getSongCount(int genre) const
{
    if (_globals.m_pOptionsRecon == NULL)
    {
        return 0;
    }
    return _globals.m_pOptionsRecon->GetMusicGenreSongCount(genre);
}

bool MSSTarget::setIsMusicEnabled(int genre, int song, bool enabled)
{
    if (genre < 0)
        return false;
    if (genre >= OptionsRecon::kNumMusicGenres)
        return false;
    if ((size_t)song >= kNumSongFlags)
        return false;

    if (enabled)
        m_EditBuffer[genre] |= 1 << song;
    else
        m_EditBuffer[genre] &= ~(1 << song);

    return true;
}

bool MSSTarget::getIsMusicEnabled(int genre, int song) const
{
    if (genre < 0)
        return false;
    if (genre >= OptionsRecon::kNumMusicGenres)
        return false;
    if ((size_t)song < kNumSongFlags)
        return (m_EditBuffer[genre] & (1 << song)) != 0;
    return false;
}
