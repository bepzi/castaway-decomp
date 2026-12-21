#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTCONSTFILE_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTCONSTFILE_H


struct AptCharacter;
struct AptConstantTable;

struct AptConstFile
{
    char aMagic[20];
    AptCharacter* pMainCharacter;
    int nConstants;
    AptConstantTable* aConstants;
};

#endif
