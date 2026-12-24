#ifndef COMMON_ENGINE_PS2_E_PS2VU1_H
#define COMMON_ENGINE_PS2_E_PS2VU1_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/ps2/e_ps2rc.h"
#include <eetypes.h>

enum EPs2MicroProgram
{
    kMicroProgramNone = -1,
    kMicroProgramState = 0,
    kMicroProgramUnknown1 = 1,
    kMicroProgramUnknown2 = 2,
    kMicroProgramRect = 3,
    kMicroProgramBillboard = 4,
    kMicroProgramAligned = 5,
    kMicroProgramTriStrip = 6,
    kNumMicroPrograms
};

static const int kVu1InstructionShift = 3;

struct EPs2MicroProgramInfo
{
    unsigned int* pCode;
    unsigned int start;
    unsigned int end;
    int region;
    int index;
    int size;
};

struct EPs2Vu1Memory
{
    static const int kNumModelMatrices = 10;

    uint64_t vertexTag[2];
    uint64_t registerTag[2];
    EVec4 unknown2;
    EVec4 maxPosition;
    EVec4 maxColor;
    EVec4 unknown5;
    EMat4 modelMatrices[kNumModelMatrices];
    EVec4 unknown46;
    EMat4 unknown47;
    EMat4 unknown51;
    EVec4 unknown55;
    EVec4 unknown56;
    EPs2Modes modes;
    EMat4 unknown59;
    EMat4 unknown63;
    EMat4 unknown67;
    int unknown71[4];
    int unknown72[4];
};

enum EPs2VertexFlag
{
    kVertexTriStrip = 2,
    kVertexRect = 3,
    kVertexPrimitiveMask = 15,
    kVertexDualTexCoords = 1 << 4,
    kVertexWeights = 1 << 5,
    kVertexUnknown6 = 1 << 6,
    kVertexShorts = 1 << 7
};

struct EPs2VertexFormat
{
    int numTexCoords;
    int texCoordType;
    unsigned int flags;
    int entry;
    unsigned int quadwordsPerVertex;
};

extern "C"
{
    extern unsigned int TriStripVU[];
    extern unsigned int TriStripShortVU[];
    extern unsigned int TriStripShortMarkOddVU[];
    extern unsigned int TriStripShortMorphVU[];
    extern unsigned int TriStripShortWeightsVU[];
    extern unsigned int TriStripShortWeightsMorphVU[];
}

class EPs2Vu1Programs
{
public:
    EPs2Vu1Programs() {}
    static void LoadProgram(int program);
    static void BuildResetPacket(unsigned int* pPacket);
    void Init();
    void GetVertexFormat(const float* texcoords,
                         const unsigned char* weights,
                         bool dualTexcoords,
                         int,
                         int,
                         short** pCallDL,
                         EPs2VertexFormat& format);
    void GetVertexFormat(const short* texcoords,
                         const unsigned char* weights,
                         bool dualTexcoords,
                         int,
                         int,
                         short** pCallDL,
                         EPs2VertexFormat& format);
    void GetVertexFormat(const short* texcoords,
                         const unsigned char* weights,
                         bool dualTexcoords,
                         int,
                         int,
                         short** pCallDL,
                         bool markOddVerts,
                         EPs2VertexFormat& format);
    int GetMicroProgram(int vertexFlags);

    static unsigned int s_modelMatrixEntry;
    static unsigned int s_modelMatricesEntry;
    static unsigned int s_viewportEntry;
    static unsigned int s_lightsEntry;
    static unsigned int s_materialEntry;
    static unsigned int s_textureMatrix1Entry;
    static unsigned int s_textureMatrix0Entry;
    static unsigned int s_unknown7Entry;
    static unsigned int s_rectEntry;
    static unsigned int s_rectRotEntry;
    static unsigned int s_particles0Entry;
    static unsigned int s_particles1Entry;
    static unsigned int s_particles2Entry;
    static unsigned int s_windowMatrixEntry;
    static unsigned int s_viewMatrixEntry;
    static unsigned int s_projectionMatrixEntry;
    static unsigned int s_sendRegistersEntry;
    static unsigned int s_unknown17Entry;
    static unsigned int s_unknown18Entry;
    static unsigned int s_unknown19Entry;
    static unsigned int s_unknown20Entry;
    static unsigned int s_unknown21Entry;
    static unsigned int s_unknown22Entry;
    static unsigned int s_unknown23Entry;
    static unsigned int s_unknown24Entry;
    static unsigned int s_unknown25Entry;
    static unsigned int s_unknown26Entry;
    static unsigned int s_unknown27Entry;
    static unsigned int s_unknown28Entry;
    static unsigned int s_unknown29Entry;
    static unsigned int s_unknown30Entry;
    static unsigned int s_unknown31Entry;
    static unsigned int s_morphWeightsEntry;

private:
    static void SendPacket(const void* pPacket);
};

extern EPs2Vu1Programs _ps2Vu1Programs;

extern EPs2MicroProgramInfo _ps2MicroPrograms[kNumMicroPrograms];

#endif
