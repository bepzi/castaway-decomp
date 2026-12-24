#include "common/engine/resource/e_rambientscore.h"
#include <EASTL/vector.h>
#include <string.h>
#include "common/base/core/e_file.h"

E_IMPLEMENT_TYPE(ERAmbientScore, 0);
E_IMPLEMENT_TYPE_STREAMING(ERAmbientScore)

ERAmbientSound::ERAmbientSound()
{
    m_point1.x = 0.0f;
    m_point1.y = 0.0f;
    m_point1.z = 0.0f;
    m_point2.x = 0.0f;
    m_point2.y = 0.0f;
    m_point2.z = 0.0f;

    m_volume = 0;
    m_looping = 0;
    m_positionType = kPositionPoint;
    m_probability = 0;
    m_radius = 0;
    m_startTime = 0;
    m_endTime = 0;
    m_angle = 0;
    m_angleVariation = 0;
    m_velocity = 0;
}

void ERAmbientSound::Load(EFile* pFile)
{
    int number = 0;
    pFile->Read(&number, sizeof(number));

    pFile->Read(&m_point1.x, sizeof(m_point1.x));
    pFile->Read(&m_point1.y, sizeof(m_point1.y));
    pFile->Read(&m_point1.z, sizeof(m_point1.z));
    pFile->Read(&m_point2.x, sizeof(m_point2.x));
    pFile->Read(&m_point2.y, sizeof(m_point2.y));
    pFile->Read(&m_point2.z, sizeof(m_point2.z));

    pFile->Read(&m_volume, 1);
    pFile->Read(&m_looping, 1);
    pFile->Read(&m_positionType, 1);
    pFile->Read(&m_probability, 1);
    pFile->Read(&m_radius, 1);
    pFile->Read(&m_startTime, 1);
    pFile->Read(&m_endTime, 1);
    pFile->Read(&m_angle, 1);
    pFile->Read(&m_angleVariation, 1);
    pFile->Read(&m_velocity, 1);

    m_samples.resize(number);
    for (int i = 0; i < number; i++)
    {
        pFile->Read(&m_samples[i], sizeof(m_samples[i]));
    }
}

void ERAmbientScore::SetName(const char* name)
{
    delete[] m_name;
    m_name = new char[strlen(name) + 1];
    strcpy(m_name, name);
}

ERAmbientScore::ERAmbientScore()
{
    m_version = 0;
    m_sign = 0;
    m_reserved = 0;
    m_size = 0;
    m_name = NULL;
    m_minSounds = 0;
    m_maxSounds = 0;
    m_volume = 0;
}

ERAmbientScore::~ERAmbientScore()
{
    if (m_name)
    {
        delete[] m_name;
    }
}

void ERAmbientScore::Load(EFile* pFile, unsigned int)
{
    char* buffer;
    pFile->Read(&m_version, sizeof(m_version));
    pFile->Read(&m_sign, sizeof(m_sign));
    pFile->Read(&m_reserved, sizeof(m_reserved));

    int str_length = 0;
    pFile->Read(&str_length, sizeof(str_length));
    // POTENTIAL RETAIL BUG: Refresh leaks the old name
    m_name = new char[str_length];
    pFile->Read(m_name, str_length);

    pFile->Read(&m_size, sizeof(m_size));
    pFile->Read(&m_minSounds, 1);
    pFile->Read(&m_maxSounds, 1);
    pFile->Read(&m_volume, 1);

    int number_of_sound = 0;
    pFile->Read(&number_of_sound, sizeof(number_of_sound));
    m_sounds.resize(number_of_sound);
    for (int i = 0; i < number_of_sound; i++)
    {
        m_sounds[i].Load(pFile);
    }
}

void ERAmbientScore::Refresh(EFile* pFile)
{
    if (pFile)
    {
        Load(pFile, 0);
    }
}
