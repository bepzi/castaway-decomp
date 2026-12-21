#ifndef COMMON_BASE_CORE_E_VISINFODECOMP_H
#define COMMON_BASE_CORE_E_VISINFODECOMP_H

class EBitArray;

class EVisInfoDecomp
{
public:
    EVisInfoDecomp() { m_pData = NULL; }
    void Init(EBitArray* data, int startDataPos);
    bool GetFrame(float frame);

protected:
    EBitArray* m_pData;
    int m_startDataPos;
};

#endif
